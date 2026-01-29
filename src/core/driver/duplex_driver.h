/**
 * @file duplex_driver.h
 * @author Chen Peng
 * @brief Duplex (two-channel) radio monitoring and direction finding receiver control driver
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_DRIVER_DUPLEX_DRIVER_H__
#define CORE_DRIVER_DUPLEX_DRIVER_H__

#include "driver.h"

namespace core {
    class DuplexDriver : public Driver {
      public:
        DuplexDriver(SDR &sdr, AntennaController &antenna_controller);
        virtual ~DuplexDriver();

      public:
        inline const uint32_t get_channel_count() const override { return 2; }

      public:
        bool process_dfind(DriverRealtimeState *drs) override;
        bool process_dfpan(DriverRealtimeState *drs) override;
        bool process_dfscan(DriverRealtimeState *drs) override;
    };
}

#endif