#include "driver_factory.h"
#include "cfg/configurator.h"
#include "core/driver/duplex_driver.h"
#include "core/driver/nonuple_driver.h"
#include "core/driver/quintuple_driver.h"
#include "core/driver/septuple_driver.h"
#include "core/driver/triple_driver.h"

using namespace cfg;

namespace core {
    std::unique_ptr<Driver> DriverFactory::create_driver(SDR &sdr, AntennaController &antenna_controller) {
        auto channe_count = Configurator::get_instance().get_channel_count();
        switch (channe_count) {
        case 1:
            return std::make_unique<MonoDriver>(sdr, antenna_controller);
        case 2:
            return std::make_unique<DuplexDriver>(sdr, antenna_controller);
        case 3:
            return std::make_unique<TripleDriver>(sdr, antenna_controller);
        case 5:
            return std::make_unique<QuintupleDriver>(sdr, antenna_controller);
        case 7:
            return std::make_unique<SeptupleDriver>(sdr, antenna_controller);
        case 9:
            return std::make_unique<NonupleDriver>(sdr, antenna_controller);
        default:
            return nullptr;
        }
    }
}