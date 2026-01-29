#include "z502ax_strategy.h"

#ifdef Z502AX

#include "z502ax/PCIE_Api.h"

namespace core {
    Z502AXStrategy::Z502AXStrategy(uint32_t device_index, uint32_t ddc_channel_index)
        : SDRStrategy(device_index, ddc_channel_index) {
    }

    Z502AXStrategy::~Z502AXStrategy() {}

    bool Z502AXStrategy::set_sampling_mode(SamplingMode value) {
        if (value == __sampling_mode) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (PCIE_CX_MODE(0, __ddc_channel_index + index, static_cast<ULONG>(value)) == FALSE) {
                    return false;
                }
            }
        } else {
            if (PCIE_CX_MODE(0, __ddc_channel_index + DDC_START_INDEX - 1, static_cast<ULONG>(value)) == FALSE) {
                return false;
            }
        }

        __sampling_mode == value;
        return true;
    }

    bool Z502AXStrategy::set_sampling_data_type(SamplingDataType value) {
        if (value == __sampling_data_type) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (PCIE_IQ_FFT_SWITCH(0, __ddc_channel_index + index, static_cast<int>(value)) == FALSE) {
                    return false;
                }
            }
        } else {
            if (PCIE_IQ_FFT_SWITCH(0, __ddc_channel_index + DDC_START_INDEX - 1, static_cast<int>(value)) == FALSE) {
                return false;
            }
        }

        __sampling_data_type = value;
        return true;
    }

    bool Z502AXStrategy::set_sampling_trigger_mode(SamplingTriggerMode value) {
        if (value == __sampling_trigger_mode) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (value == SamplingTriggerMode::Monitoring) {
                    if (PCIE_SetRFPScanMode(__ddc_channel_index + index, 1) == FALSE) {
                        return false;
                    }
                } else if (value == SamplingTriggerMode::MonitoringScan) {
                    if (PCIE_SetRFPScanMode(__ddc_channel_index + index, 0) == FALSE) {
                        return false;
                    }
                } else if (value == SamplingTriggerMode::TDOA) {
                    if (PCIE_SetRFPScanMode(__ddc_channel_index + index, 2) == FALSE) {
                        return false;
                    }
                } else {
                    return false;
                    // if (value == SamplingTriggerMode::DirectionFinding) {
                    //     return PCIE_CX_MODE(0, __ddc_channel_index + DDC_START_INDEX - 1, 0) == TRUE;
                    // }
                }
            }
        } else {
            if (value == SamplingTriggerMode::Monitoring) {
                if (PCIE_SetRFPScanMode(__ddc_channel_index + DDC_START_INDEX - 1, 1) == FALSE) {
                    return false;
                }
            } else if (value == SamplingTriggerMode::MonitoringScan) {
                if (PCIE_SetRFPScanMode(__ddc_channel_index + DDC_START_INDEX - 1, 0) == FALSE) {
                    return false;
                }
            } else {
                return false;
                // if (PCIE_SetRFPScanMode(__ddc_channel_index + DDC_START_INDEX - 1, 1) == FALSE) {
                //     return false;
                // }
                // if (value == SamplingTriggerMode::DirectionFinding) {
                //     return PCIE_CX_MODE(0, __ddc_channel_index + DDC_START_INDEX - 1, 0) == TRUE;
                // }
            }
        }

        __sampling_trigger_mode = value;
        return true;
    }

    bool Z502AXStrategy::set_sampling_upside_down(bool value) {
        return false;
    }

    bool Z502AXStrategy::set_window_type_of_fft_mode(Window value) {
        return false;
    }

    bool Z502AXStrategy::set_detection_of_fft_mode(InnerDetection value, uint32_t time) {
        return false;
    }

    bool Z502AXStrategy::set_data_count(uint32_t valid_count, uint32_t invalid_count) {
        if (valid_count == __valid_data_count && invalid_count == __invalid_data_count) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (PCIE_IQLengthSet(0, __ddc_channel_index + index, valid_count) == FALSE) {
                    return false;
                }
                if (__sampling_trigger_mode == SamplingTriggerMode::DirectionFinding) {
                    if (ReducePoints(0, invalid_count) == FALSE) {
                        return false;
                    }
                }
            }
        } else {
            if (PCIE_IQLengthSet(0, __ddc_channel_index + DDC_START_INDEX - 1, valid_count) == FALSE) {
                return false;
            }
            if (__sampling_trigger_mode == SamplingTriggerMode::DirectionFinding) {
                if (ReducePoints(0, invalid_count) == FALSE) {
                    return false;
                }
            }
        }

        __valid_data_count = valid_count;
        __invalid_data_count = invalid_count;
        return true;
    }

    bool Z502AXStrategy::open_device() {
        return SBKQ(0) == TRUE;
    }

    bool Z502AXStrategy::close_device() {
        return SBGB(0) == TRUE;
    }

    bool Z502AXStrategy::reset_device() {
        return PCIE_BoardReset(0) == TRUE;
    }

    bool Z502AXStrategy::start() {
        if (__ddc_channel_index == 0) {
            PCIE_ThreadCtl(0, 1);
            return PCIE_WorkCtl(0, 0, 1) == TRUE;
        } else {
            PCIE_ThreadCtl(__ddc_channel_index + DDC_START_INDEX - 1, 1);
            return PCIE_WorkCtl(0, __ddc_channel_index + DDC_START_INDEX - 1, 1) == TRUE;
        }
    }

    bool Z502AXStrategy::stop() {
        if (__ddc_channel_index == 0) {
            PCIE_ThreadCtl(0, 0);
            return PCIE_WorkCtl(0, 0, 0) == TRUE;
        } else {
            PCIE_ThreadCtl(__ddc_channel_index + DDC_START_INDEX - 1, 0);
            return PCIE_WorkCtl(0, __ddc_channel_index + DDC_START_INDEX - 1, 0) == TRUE;
        }
    }

    bool Z502AXStrategy::send_antenna_code(uint32_t port_number, AntennaType antenna_type, const int32_t *code, uint32_t code_length) const {
        if (__ddc_channel_index == 0) {
            // return PCIE_SetAnteEnabled(0, code, code_length, __invalid_data_count) == TRUE;
            return false;
        }
        return true;
    }

    bool Z502AXStrategy::set_rf_steady_time(uint32_t time) {
        // auto reference_time = std::chrono::high_resolution_clock::now();
        // auto stablization_period = std::chrono::microseconds(time);
        // auto span = std::chrono::microseconds(0);
        // while (span < stablization_period) {
        //     auto now = std::chrono::high_resolution_clock::now();
        //     span = std::chrono::duration_cast<std::chrono::microseconds>(now - reference_time);
        // }

        __rf_steady_time = time;
        return true;
    }

    bool Z502AXStrategy::set_data_callback_handler(pfnDataRecv handler) {
        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                SetChDataRecv(__ddc_channel_index + index, handler);
            }
        } else {
            SetChDataRecv(__ddc_channel_index + DDC_START_INDEX - 1, handler);
        }
        return true;
    }

    bool Z502AXStrategy::set_rf_code(uint32_t rf_control_count, uint64_t code, uint32_t code_bits_length) {
        for (auto index = 0; index < rf_control_count; ++index) {
            if (PCIE_RFControlCode(0, 0, __device_index + index, reinterpret_cast<int *>(&code), code_bits_length, 0) == FALSE) {
                return false;
            }
        }
        return true;
    }

    bool Z502AXStrategy::get_rf_result_code(uint64_t code, uint32_t code_bits_length, uint64_t &result_code) {
        return false;
    }

    bool Z502AXStrategy::set_rf_codes(uint32_t rf_control_count, const uint64_t *codes, const int32_t *antenna_codes, const uint8_t *sampling_upside_down, uint32_t count, uint32_t code_bits_length) {
        std::unique_ptr<ULONG[][4]> temp_codes(new ULONG[count][4]);
        std::unique_ptr<ULONG[]> temp_antenna_codes = (antenna_codes == nullptr ? nullptr : std::make_unique<ULONG[]>(count));
        std::unique_ptr<int[]> temp_sampling_upside_down(new int[count]);

        for (uint32_t index = 0; index < count; ++index) {
            std::memset(temp_codes[index], 0, sizeof(ULONG) * 4);
            temp_codes[index][0] = static_cast<ULONG>(codes[index]);
            if (temp_antenna_codes != nullptr) {
                temp_antenna_codes[index] = static_cast<ULONG>(antenna_codes[index]);
            }
            temp_sampling_upside_down[index] = static_cast<ULONG>(sampling_upside_down[index]);
        }

        for (uint32_t index = 0; index < DDC_START_INDEX; ++index) {
            if (!PCIE_SetScanCodes_v2(index, reinterpret_cast<const ULONG **>(temp_codes.get()), temp_antenna_codes.get(), count, static_cast<ULONG>(code_bits_length), temp_sampling_upside_down.get(), static_cast<int>(__rf_steady_time))) {
                return false;
            }
        }
        return true;
    }

    bool Z502AXStrategy::set_if_frequency(uint64_t frequency) {
        if (__frequency == frequency) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (PCIE_DDCZPSZ(0, __ddc_channel_index + DDC_START_INDEX - 1, frequency) == FALSE) {
                    return false;
                }
            }
        } else {
            if (PCIE_DDCZPSZ(0, __ddc_channel_index + DDC_START_INDEX - 1, frequency) == FALSE) {
                return false;
            }
        }

        __frequency = frequency;
        return true;
    }

    bool Z502AXStrategy::set_if_bandwidth(uint64_t bandwidth) {
        return false;
    }

    bool Z502AXStrategy::set_if_bandwidth(uint32_t bandwidth_index) {
        if (__bandwidth_index == bandwidth_index) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            for (auto index = 0; index < DDC_START_INDEX; ++index) {
                if (PCIE_BandWidth(0, __ddc_channel_index + index, bandwidth_index) == FALSE) {
                    return false;
                }
            }
        } else {
            if (PCIE_BandWidth(0, __ddc_channel_index + DDC_START_INDEX - 1, bandwidth_index) == FALSE) {
                return false;
            }
        }

        __bandwidth_index = bandwidth_index;
        return true;
    }
}

#endif