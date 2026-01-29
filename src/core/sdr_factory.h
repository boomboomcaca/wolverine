/**
 * @file sdr_factory.h
 * @author Chen Peng
 * @brief Factory class for creating SDR objects
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_SDR_FACTORY_H__
#define CORE_SDR_FACTORY_H__

#include "core/sdr/sdr.h"
#include <memory>

namespace core {
    class SDRFactory {
      public:
        SDRFactory() = delete;
        ~SDRFactory() = delete;
        SDRFactory(const SDRFactory &) = delete;
        SDRFactory(SDRFactory &&) = delete;
        SDRFactory &operator=(const SDRFactory &) = delete;
        SDRFactory &operator=(SDRFactory &&) = delete;

      public:
        static std::unique_ptr<SDR> create_sdr(uint32_t device_index, uint32_t ddc_channel_index);
    };
}

#endif