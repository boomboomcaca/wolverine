#include "z702bx_strategy.h"

#ifdef Z702BX

#include "z702bx/z702bx.h"

namespace core {

    int Z702BXStrategy::__device_fd = -1;

    Z702BXStrategy::Z702BXStrategy(uint32_t device_index, uint32_t ddc_channel_index)
        : SDRStrategy(device_index, ddc_channel_index) {
    }

    Z702BXStrategy::~Z702BXStrategy() {}

    bool Z702BXStrategy::set_sampling_mode(SamplingMode value) {
        if (value == __sampling_mode) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSetTransportMode(__device_fd, __ddc_channel_index + index, static_cast<int>(value))) {
                    return false;
                }
            }
        } else {
            if (!zxSetTransportMode(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, static_cast<int>(value))) {
                return false;
            }
        }

        __sampling_mode = value;
        return true;
    }

    bool Z702BXStrategy::set_sampling_data_type(SamplingDataType value) {
        if (value == __sampling_data_type) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSetDataType(__device_fd, __ddc_channel_index + index, static_cast<int>(value))) {
                    return false;
                }
            }
        } else {
            if (!zxSetDataType(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, static_cast<int>(value))) {
                return false;
            }
        }

        __sampling_data_type = value;
        return true;
    }

    bool Z702BXStrategy::set_sampling_trigger_mode(SamplingTriggerMode value) {
        if (value == __sampling_trigger_mode) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSetWorkMode(__device_fd, __ddc_channel_index + index, static_cast<int>(value))) {
                    return false;
                }
            }
        } else {
            if (!zxSetWorkMode(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, static_cast<int>(value))) {
                return false;
            }
        }

        __sampling_trigger_mode = value;
        return true;
    }

    bool Z702BXStrategy::set_sampling_upside_down(bool value) {
        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSetIsUpside(__device_fd, __ddc_channel_index + index, value ? 1 : 0)) {
                    return false;
                }
            }
        } else {
            if (!zxSetIsUpside(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, value ? 1 : 0)) {
                return false;
            }
        }
        return true;
    }

    bool Z702BXStrategy::set_window_type_of_fft_mode(Window value) {
        if (value == __window_type_of_fft_mode) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSelectWindow(__device_fd, __ddc_channel_index + index, static_cast<int>(value))) {
                    return false;
                }
            }
        } else {
            if (!zxSelectWindow(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, static_cast<int>(value))) {
                return false;
            }
        }

        __window_type_of_fft_mode = value;
        return true;
    }

    bool Z702BXStrategy::set_detection_of_fft_mode(InnerDetection value, uint32_t time) {
        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSetDetector(__device_fd, __ddc_channel_index + index, static_cast<int>(value), time)) {
                    return false;
                }
            }
        } else {
            if (!zxSetDetector(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, static_cast<int>(value), time)) {
                return false;
            }
        }
        return true;
    }

    bool Z702BXStrategy::set_data_count(uint32_t valid_count, uint32_t invalid_count) {
        if (valid_count == __valid_data_count && invalid_count == __invalid_data_count) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSetPointCount(__device_fd, __ddc_channel_index + index, valid_count)) {
                    return false;
                }
                if (__sampling_trigger_mode == SamplingTriggerMode::DirectionFinding) {
                    if (!zxSetChReducePoints(__device_fd, __ddc_channel_index + index, invalid_count)) {
                        return false;
                    }
                }
            }
        } else {
            if (!zxSetPointCount(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, valid_count)) {
                return false;
            }
            if (__sampling_trigger_mode == SamplingTriggerMode::DirectionFinding) {
                if (!zxSetChReducePoints(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, invalid_count)) {
                    return false;
                }
            }
        }

        __valid_data_count = valid_count;
        __invalid_data_count = invalid_count;
        return true;
    }

    bool Z702BXStrategy::open_device() {
        initDevManager();
        __device_fd = zxOpenDev("/dev/zxaxi");
        return __device_fd > 0;
    }

    bool Z702BXStrategy::close_device() {
        if (__device_fd <= 0) {
            return false;
        }
        zxCloseDev(__device_fd);
        destoryDevManager();
        return true;
    }

    bool Z702BXStrategy::reset_device() {
        return zxResetDev(__device_fd);
    }

    bool Z702BXStrategy::start() {
        if (__ddc_channel_index == 0) {
            return zxStartCh(__device_fd, __sampling_trigger_mode != SamplingTriggerMode::DirectionFinding ? __ddc_channel_index : __ddc_channel_index + 1);
        } else {

            return zxStartCh(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1);
        }
    }

    bool Z702BXStrategy::stop() {
        if (__ddc_channel_index == 0) {
            return zxStopCh(__device_fd, __sampling_trigger_mode != SamplingTriggerMode::DirectionFinding ? __ddc_channel_index : __ddc_channel_index + 1);
        } else {
            return zxStopCh(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1);
        }
    }

    bool Z702BXStrategy::send_antenna_code(uint32_t port_number, AntennaType antenna_type, const int32_t *code, uint32_t code_length) const {
        if (__ddc_channel_index == 0) {
            // return zxSetAnteList(__device_fd, port_number, antenna_type == AntennaType::DirectionFinding ? 1 : 0, code, code_length);
            return zxSetAnteList(__device_fd, port_number, 1, code, code_length) && zxSetAnteList(__device_fd, port_number, 0, code, code_length);
        }
        return true;
    }

    bool Z702BXStrategy::set_rf_steady_time(uint32_t time) {
        __rf_steady_time = time;
        return zxSetdelay(__device_fd, time);
    }

    bool Z702BXStrategy::set_data_callback_handler(std::function<int(int, void *, int, bool)> handler) {
        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSetDataCallback(__device_fd, __ddc_channel_index + index, handler)) {
                    return false;
                }
            }
            return true;
        } else {
            return zxSetDataCallback(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, handler);
        }
    }

    bool Z702BXStrategy::set_rf_code(uint32_t rf_control_count, uint64_t code, uint32_t code_bits_length) {
        for (auto index = 0; index < rf_control_count; ++index) {
            if (!zxSendRFControlCode(__device_fd, __device_index + index, reinterpret_cast<const int *>(&code), code_bits_length)) {
                return false;
            }
        }
        return true;
    }

    bool Z702BXStrategy::get_rf_result_code(uint64_t code, uint32_t code_bits_length, uint64_t &result_code) {
        return zxGetRFStatus(__device_fd, __device_index, code, code_bits_length, result_code);
    }

    bool Z702BXStrategy::set_rf_codes(uint32_t rf_control_count, const uint64_t *codes, const int32_t *antenna_codes, const uint8_t *sampling_upside_down, uint32_t count, uint32_t code_bits_length) {
        // for (uint32_t index = 0; index < DDC_START_INDEX; ++index) {
        //     if (!zxSetScanCodes(__device_fd, __ddc_channel_index + index, reinterpret_cast<const int *>(codes), antenna_codes, reinterpret_cast<const char *>(sampling_upside_down), count, code_bits_length, __rf_steady_time)) {
        //         return false;
        //     }
        // }
        // return true;
        for (uint32_t index = 0; index < DDC_START_INDEX; ++index) {
            for (uint32_t i = 0; i < count; ++i) {
                zxSetscanCode(__device_fd, __ddc_channel_index + index, reinterpret_cast<const int *>(&codes[i]), 0, static_cast<char>(sampling_upside_down[i]), code_bits_length, i, 0);
            }
            // zxSetdelay(__device_fd, __rf_steady_time);
            zxSetscancount(__device_fd, __ddc_channel_index + index, count);
        }
    }

    bool Z702BXStrategy::set_if_frequency(uint64_t frequency) {
        if (__frequency == frequency) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSetCenterFrequency(__device_fd, __ddc_channel_index + index, frequency)) {
                    return false;
                }
            }
        } else {
            if (!zxSetCenterFrequency(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, frequency)) {
                return false;
            }
        }

        __frequency = frequency;
        return true;
    }

    bool Z702BXStrategy::set_if_bandwidth(uint64_t bandwidth) {
        if (__bandwidth == bandwidth) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (!zxSetBandwidth(__device_fd, __ddc_channel_index + index, bandwidth)) {
                    return false;
                }
            }
        } else {
            if (!zxSetBandwidth(__device_fd, __ddc_channel_index + DDC_START_INDEX - 1, bandwidth)) {
                return false;
            }
        }

        __bandwidth = bandwidth;
        return true;
    }

    bool Z702BXStrategy::set_if_bandwidth(uint32_t bandwidth_index) {
        return false;
    }

}

#endif