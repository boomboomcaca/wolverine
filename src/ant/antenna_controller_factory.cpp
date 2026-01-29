#include "antenna_controller_factory.h"

namespace ant {
    std::unique_ptr<AntennaController> AntennaControllerFactory::create_antenna_controller() {
        return std::make_unique<AntennaController>();
    }
}