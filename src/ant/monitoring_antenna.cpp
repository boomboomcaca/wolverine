#include "monitoring_antenna.h"
#include "bll/common_enum.h"
#include <memory>

using namespace bll;

namespace ant {
    MonitoringAntenna::MonitoringAntenna(const AntennaInfo &antenna_info) {
        const auto &monitoring_antenna_info = static_cast<const MonitoringAntennaInfo &>(antenna_info);
        __antenna_info.reset(new MonitoringAntennaInfo(monitoring_antenna_info));
        __antenna_info->antenna_type = AntennaType::Monitoring;
    }

    MonitoringAntenna::~MonitoringAntenna() {}

    MonitoringAntenna::MonitoringAntenna(const MonitoringAntenna &antenna) {
        auto *monitoring_antenn_info = static_cast<MonitoringAntennaInfo *>(__antenna_info.get());
        __antenna_info.reset(new MonitoringAntennaInfo(*monitoring_antenn_info));
    }

    MonitoringAntenna::MonitoringAntenna(MonitoringAntenna &&antenna) {
        __antenna_info = std::move(antenna.__antenna_info);
    }

    MonitoringAntenna &MonitoringAntenna::operator=(const MonitoringAntenna &antenna) {
        if (this != &antenna) {
            auto *monitoring_antenna_info = static_cast<MonitoringAntennaInfo *>(__antenna_info.get());
            __antenna_info.reset(new MonitoringAntennaInfo(*monitoring_antenna_info));
        }
        return *this;
    }

    MonitoringAntenna &MonitoringAntenna::operator=(MonitoringAntenna &&antenna) {
        if (this != &antenna) {
            __antenna_info = std::move(antenna.__antenna_info);
        }
        return *this;
    }

    bool MonitoringAntenna::switch_on(const SwitchExtension &switch_extension) {
        if (!__antenna_info) {
            return false;
        }

        auto *monitoring_antenna_info = static_cast<MonitoringAntennaInfo *>(__antenna_info.get());
        if (monitoring_antenna_info->antenna_mode == AntennaMode::Passive) {
            int temp_passive_on_code = monitoring_antenna_info->passive_code;
            return switch_extension.send_antenna_code(monitoring_antenna_info->port_number, AntennaType::Monitoring, &temp_passive_on_code, 1);
        } else if (monitoring_antenna_info->antenna_mode == AntennaMode::Active) {
            int temp_active_on_code = monitoring_antenna_info->active_code;
            return switch_extension.send_antenna_code(monitoring_antenna_info->port_number, AntennaType::Monitoring, &temp_active_on_code, 1);
        } else {
            return false;
        }
    }

    bool MonitoringAntenna::switch_off(const SwitchExtension &switch_extension) {
        if (!__antenna_info) {
            return false;
        }

        auto *monitoring_antenna_info = static_cast<MonitoringAntennaInfo *>(__antenna_info.get());
        int temp_off_code = monitoring_antenna_info->off_code;
        switch_extension.send_antenna_code(monitoring_antenna_info->port_number, AntennaType::Monitoring, &temp_off_code, 1);

        return true;
    }

    bool MonitoringAntenna::get_antenna_factor(int16_t *factor, uint32_t factor_length, uint64_t start_frequency, uint64_t step_frequency) {
        if (!factor || factor_length <= 0 || start_frequency <= 0 || step_frequency <= 0) {
            return false;
        }

        if (!__antenna_info) {
            return false;
        }

        auto *monitoring_antenna_info = static_cast<MonitoringAntennaInfo *>(__antenna_info.get());
        if (monitoring_antenna_info->antenna_mode == AntennaMode::Passive) {
            Antenna::get_antenna_factor(factor, factor_length, start_frequency, step_frequency);
        } else if (monitoring_antenna_info->antenna_mode == AntennaMode::Active) {
            // TODO: implementation depends on actual requirements.
            std::memset(factor, 0, factor_length * sizeof(int16_t));
        }

        return true;
    }

    bool MonitoringAntenna::get_antenna_factor(int16_t *factor, uint64_t *frequencies, uint32_t frequency_factor_length) {
        if (!factor || !frequencies || frequency_factor_length <= 0) {
            return false;
        }

        if (!__antenna_info) {
            return false;
        }

        auto *monitoring_antenna_info = static_cast<MonitoringAntennaInfo *>(__antenna_info.get());
        if (monitoring_antenna_info->antenna_mode == AntennaMode::Passive) {
            Antenna::get_antenna_factor(factor, frequencies, frequency_factor_length);
        } else if (monitoring_antenna_info->antenna_mode == AntennaMode::Active) {
            // TODO: implementation depends on actual requirements.
            std::memset(factor, 0, frequency_factor_length * sizeof(int16_t));
        }

        return true;
    }
}