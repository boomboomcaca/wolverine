/**
 * @file quintuple_driver.h
 * @author Chen Peng
 * @brief Quintuple (five-channel) radio monitoring and direction finding receiver control driver
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_DRIVER_QUINTUPLE_DRIVER_H__
#define CORE_DRIVER_QUINTUPLE_DRIVER_H__

#include "bll/sse_extension.h"
#include "driver.h"

using namespace bll;

namespace core {
    class QuintupleDriver : public Driver, public SSExtension {
      public:
        QuintupleDriver(SDR &sdr, AntennaController &antenna_controller);
        virtual ~QuintupleDriver();

      public:
        inline const uint32_t get_channel_count() const override { return 5; }

      public:
        bool process_dfind(DriverRealtimeState *drs) override;
        bool process_dfpan(DriverRealtimeState *drs) override;
        bool process_dfscan(DriverRealtimeState *drs) override;
        bool process_sse(DriverRealtimeState *drs) override;
    };
}

#endif