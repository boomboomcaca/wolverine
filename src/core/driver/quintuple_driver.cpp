#include "quintuple_driver.h"

namespace core {
    QuintupleDriver::QuintupleDriver(SDR &sdr, AntennaController &antenna_controller)
        : Driver(sdr, antenna_controller),
          SSExtension(__radio_control_information->minimum_frequency, __radio_control_information->maximum_frequency, 5) {
    }

    QuintupleDriver::~QuintupleDriver() {
    }

    bool QuintupleDriver::process_dfind(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

    bool QuintupleDriver::process_dfpan(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

    bool QuintupleDriver::process_dfscan(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

    bool QuintupleDriver::process_sse(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

}