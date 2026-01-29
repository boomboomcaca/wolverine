/**
 * @file driver_factory.h
 * @author Chen Peng
 * @brief Factory class for creating radio monitoring and direction finding receiver control driver objects
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_DRIVER_FACTORY_H__
#define CORE_DRIVER_FACTORY_H__

#include "core/driver/driver.h"
#include <memory>

namespace core {
    class DriverFactory {
      public:
        DriverFactory() = delete;
        ~DriverFactory() = delete;
        DriverFactory(const DriverFactory &) = delete;
        DriverFactory(DriverFactory &&) = delete;
        DriverFactory &operator=(const DriverFactory &) = delete;
        DriverFactory &operator=(DriverFactory &&) = delete;

      public:
        static std::unique_ptr<Driver> create_driver(SDR &sdr, AntennaController &antenna_controller);
    };
}

#endif