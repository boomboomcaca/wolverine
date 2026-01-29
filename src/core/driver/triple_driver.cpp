#include "triple_driver.h"

namespace core {
    TripleDriver::TripleDriver(SDR &sdr, AntennaController &antenna_controller)
        : Driver(sdr, antenna_controller),
          SSExtension(__radio_control_information->minimum_frequency, __radio_control_information->maximum_frequency, 3) {
    }

    TripleDriver::~TripleDriver() {
    }

    bool TripleDriver::process_dfind(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

    bool TripleDriver::process_dfpan(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

    bool TripleDriver::process_dfscan(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

    bool TripleDriver::process_sse(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }
}