#include "nonuple_driver.h"

namespace core {
    NonupleDriver::NonupleDriver(SDR &sdr, AntennaController &antenna_controller)
        : Driver(sdr, antenna_controller),
          SSExtension(__radio_control_information->minimum_frequency, __radio_control_information->maximum_frequency, 9) {
    }

    NonupleDriver::~NonupleDriver() {
    }

    bool NonupleDriver::process_dfind(DriverRealtimeState *drs) {
        // TODO:
        return true;
    }

    bool NonupleDriver::process_dfpan(DriverRealtimeState *drs) {
        // TODO:
        return true;
    }

    bool NonupleDriver::process_dfscan(DriverRealtimeState *drs) {
        // TODO:
        return true;
    }

    bool NonupleDriver::process_sse(DriverRealtimeState *drs) {
        // TODO:
        return true;
    }
}