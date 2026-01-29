/**
 * @file antenna_controller_factory.h
 * @author Chen Peng
 * @brief Factory class providing antenna controller interfaces.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef ANT_ANTENNA_CONTROLLER_FACTORY_H__
#define ANT_ANTENNA_CONTROLLER_FACTORY_H__

#include "antenna_controller.h"
#include <memory>

namespace ant {
    class AntennaControllerFactory {
      public:
        AntennaControllerFactory() = delete;
        ~AntennaControllerFactory() = delete;
        AntennaControllerFactory(const AntennaControllerFactory &) = delete;
        AntennaControllerFactory(AntennaControllerFactory &&) = delete;
        AntennaControllerFactory &operator=(const AntennaControllerFactory &) = delete;
        AntennaControllerFactory &operator=(AntennaControllerFactory &&) = delete;

      public:
        static std::unique_ptr<AntennaController> create_antenna_controller();
    };
}

#endif
