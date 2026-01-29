#include "antenna.h"

namespace ant {
    Antenna::Antenna() {}

    Antenna::~Antenna() {}

    bool Antenna::get_antenna_id(std::string &id) const {
        if (!__antenna_info) {
            return false;
        }

        id = __antenna_info->id;
        return true;
    }

    bool Antenna::get_antenna_name(std::string &name) const {
        if (!__antenna_info) {
            return false;
        }

        name = __antenna_info->name;
        return true;
    }

    bool Antenna::get_antenna_type(AntennaType &antenna_type) const {
        if (!__antenna_info) {
            return false;
        }

        antenna_type = __antenna_info->antenna_type;
        return true;
    }

    bool Antenna::get_antenna_polarization(Polarization &polarization) const {
        if (!__antenna_info) {
            return false;
        }

        polarization = __antenna_info->polarization;
        return true;
    }

    bool Antenna::get_antenna_info(AntennaInfo *&antenna_info) const {
        if (!__antenna_info) {
            return false;
        }

        antenna_info = __antenna_info.get();
        return true;
    }

    bool Antenna::frequency_in_range(uint64_t frequency) const {
        if (!__antenna_info) {
            return false;
        }

        return __antenna_info->minimum_frequency <= frequency && frequency <= __antenna_info->maximum_frequency;
    }

    bool Antenna::get_antenna_factor(int16_t *factor, uint32_t factor_length, uint64_t start_frequency, uint64_t step_frequency) {
        if (!factor || factor_length <= 0 || start_frequency <= 0 || step_frequency <= 0) {
            return false;
        }
        // TODO: TBD, implementation depends on actual requirements.
        std::memset(factor, 0, factor_length * sizeof(int16_t));

        return true;
    }

    bool Antenna::get_antenna_factor(int16_t *factor, uint64_t *frequencies, uint32_t frequency_factor_length) {
        if (!factor || !frequencies || frequency_factor_length <= 0) {
            return false;
        }
        std::memset(factor, 0, frequency_factor_length * sizeof(int16_t));

        return true;
    }
}