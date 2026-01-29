/**
 * @file nonuple_driver.h
 * @author Chen Peng
 * @brief Nonuple (nine-channel) radio monitoring and direction finding receiver control driver
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_DRIVER_NONUPLE_DRIVER_H__
#define CORE_DRIVER_NONUPLE_DRIVER_H__

#include "bll/sse_extension.h"
#include "driver.h"

using namespace bll;

namespace core {
    class NonupleDriver : public Driver, public SSExtension {
      public:
        NonupleDriver(SDR &sdr, AntennaController &antenna_controller);
        virtual ~NonupleDriver();

      public:
        inline const uint32_t get_channel_count() const override { return 9; }

      public:
        bool process_dfind(DriverRealtimeState *drs) override;
        bool process_dfpan(DriverRealtimeState *drs) override;
        bool process_dfscan(DriverRealtimeState *drs) override;
        bool process_sse(DriverRealtimeState *drs) override;
    };
}

#endif