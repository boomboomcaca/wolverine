#include "septuple_driver.h"

namespace core {
    SeptupleDriver::SeptupleDriver(SDR &sdr, AntennaController &antenna_controller)
        : Driver(sdr, antenna_controller),
          SSExtension(__radio_control_information->minimum_frequency, __radio_control_information->maximum_frequency, 7) {
    }

    SeptupleDriver::~SeptupleDriver() {
    }

    bool SeptupleDriver::process_dfind(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

    bool SeptupleDriver::process_dfpan(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

    bool SeptupleDriver::process_dfscan(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }

    bool SeptupleDriver::process_sse(DriverRealtimeState *drs) {
        // TODO:
        return false;
    }
}