/**
 * @file monitoring_antenna.h
 * @author Chen Peng
 * @brief Radio monitoring antenna class providing antenna switches and antenna factor interfaces.
 * @remarks Here why we override the get_antenna_factor() function is that the monitoring antenna factor will changed according to the antenna mode.
 * Even if the frequency and the polarization do not change, the antenna factor will be different in passive mode and active mode.
 * While, in most cases, the direction finding antenna always keep the same antenna mode, so we do not override the get_antenna_factor() function in direction finding antenna.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef ANT_MONITORING_ANTENNA_H__
#define ANT_MONITORING_ANTENNA_H__

#include "antenna.h"
#include "bll/common_struct.h"

using namespace bll;

namespace ant {
    class MonitoringAntenna : public Antenna {
      public:
        MonitoringAntenna(const AntennaInfo &antenna_info);
        virtual ~MonitoringAntenna();

      public:
        MonitoringAntenna(const MonitoringAntenna &antenna);
        MonitoringAntenna(MonitoringAntenna &&antenna);
        MonitoringAntenna &operator=(const MonitoringAntenna &antenna);
        MonitoringAntenna &operator=(MonitoringAntenna &&antenna);

      public:
        bool switch_on(const SwitchExtension &switch_extension) override;
        bool switch_off(const SwitchExtension &switch_extension) override;

      public:
        bool get_antenna_factor(int16_t *factor, uint32_t factor_length, uint64_t start_frequency, uint64_t step_frequency) override;
        bool get_antenna_factor(int16_t *factor, uint64_t *frequencies, uint32_t frequency_factor_length) override;
    };
}

#endif