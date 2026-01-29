#include "circular_dfind_antenna.h"
#include "music.h"
#include <fstream>
#include <iostream>
#include <memory>

namespace ant {
    static std::string get_cci_calibration_file(const CircularDFindAntennaInfo &circular_antenna_info) {

        uint8_t buffer[128];
        char polar_ch[3] = {'h', 'v', 'c'};
        std::memset(buffer, 0, 128);
        auto buffer_size = std::sprintf(reinterpret_cast<char *>(buffer), "%c%d-%d.dcc",
                                        polar_ch[static_cast<uint32_t>(circular_antenna_info.polarization)],
                                        static_cast<uint32_t>(circular_antenna_info.minimum_frequency / 1e6),
                                        static_cast<uint32_t>(circular_antenna_info.maximum_frequency / 1e6));
        return std::string(reinterpret_cast<char *>(buffer), buffer_size);
    }

    static float get_angle_by_ratio(float begin_angle, float end_angle, float ratio) {
        if (ratio <= 0) {
            return begin_angle;
        } else if (ratio >= 1) {
            return end_angle;
        } else {
            auto begin = std::complex<float>(std::cos(begin_angle), std::sin(begin_angle));
            auto end = std::complex<float>(std::cos(end_angle), std::sin(end_angle));
            auto value = begin + (end - begin) * ratio;
            return std::atan2(value.imag(), value.real());
        }
    }

    CircularDFindAntenna::CircularDFindAntenna(const AntennaInfo &antenna_info)
        : __cci_frequency_omni_character_hit_set(),
          __cci_character_buffer(nullptr),
          __cci_character_buffer_size(0),
          __cci_theroetical_character_buffer(nullptr),
          __cci_theroetical_character_buffer_size(0) {

        const auto &circular_antenna_info = static_cast<const CircularDFindAntennaInfo &>(antenna_info);
        __antenna_info.reset(new CircularDFindAntennaInfo(circular_antenna_info));
        __antenna_info->antenna_type = AntennaType::DirectionFinding;
        if (circular_antenna_info.maximum_frequency < circular_antenna_info.minimum_frequency || circular_antenna_info.calibration_frequency_step <= 0 || circular_antenna_info.calibration_h_angle_step <= 0 || circular_antenna_info.calibration_v_angle_step <= 0) {
            return;
        }

        auto h_angle_count = 360 / circular_antenna_info.calibration_h_angle_step;
        auto v_angle_count = 90 / circular_antenna_info.calibration_v_angle_step;
        uint32_t character_count_per_angle_per_frequency = 0;
        get_character_count_per_angle_per_frequency(character_count_per_angle_per_frequency);

        /**
         * @brief theroetical dfind character buffers with frequency resolution 1MHz
         */
        auto theroetical_frequency_count = (circular_antenna_info.maximum_frequency - circular_antenna_info.minimum_frequency) / 1000000 + 1;
        __cci_theroetical_character_buffer_size = theroetical_frequency_count * h_angle_count * v_angle_count * character_count_per_angle_per_frequency * sizeof(float);
        __cci_theroetical_character_buffer = new uint8_t[__cci_theroetical_character_buffer_size];
        std::memset(__cci_theroetical_character_buffer, 0, __cci_theroetical_character_buffer_size);

        /**
         * @brief experimental dfind character buffers with specified frequency resolution
         */
        auto frequency_count = ((circular_antenna_info.maximum_frequency - circular_antenna_info.minimum_frequency) / circular_antenna_info.calibration_frequency_step) + 1;
        auto theory_dcc_size = frequency_count * h_angle_count * v_angle_count * character_count_per_angle_per_frequency * sizeof(float);
        auto file_name = get_cci_calibration_file(circular_antenna_info);
        std::ifstream file_(file_name, std::ios::binary);
        try {
            if (file_.is_open()) {
                file_.seekg(0, std::ios::end);
                auto file_size = file_.tellg();
                file_.seekg(0, std::ios::beg);
                __cci_character_buffer = new uint8_t[file_size];
                __cci_character_buffer_size = file_size;
                file_.read(reinterpret_cast<char *>(__cci_character_buffer), file_size);
                file_.close();
            } else {
                __cci_character_buffer_size = theory_dcc_size;
                __cci_character_buffer = new uint8_t[__cci_character_buffer_size];
                std::memset(__cci_character_buffer, 0, __cci_character_buffer_size);
            }
        } catch (const std::exception &ex) {
            std::cerr << RED << "Error occurs in file: " << __FILE__ << ", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            if (file_.is_open()) {
                file_.close();
            }
        }
    }

    CircularDFindAntenna::~CircularDFindAntenna() {
        if (__cci_character_buffer) {
            delete[] __cci_character_buffer;
            __cci_character_buffer = nullptr;
        }
        if (__cci_theroetical_character_buffer) {
            delete[] __cci_theroetical_character_buffer;
            __cci_theroetical_character_buffer = nullptr;
        }
        __cci_frequency_omni_character_hit_set.clear();
    }

    CircularDFindAntenna::CircularDFindAntenna(const CircularDFindAntenna &antenna) {
        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(antenna.__antenna_info.get());
        __antenna_info.reset(new CircularDFindAntennaInfo(*circular_antenna_info));

        if (__cci_character_buffer) {
            delete[] __cci_character_buffer;
        }
        __cci_character_buffer_size = antenna.__cci_character_buffer_size;
        __cci_character_buffer = new uint8_t[__cci_character_buffer_size];
        std::memcpy(__cci_character_buffer, antenna.__cci_character_buffer, __cci_character_buffer_size);

        if (__cci_theroetical_character_buffer) {
            delete[] __cci_theroetical_character_buffer;
        }
        __cci_theroetical_character_buffer_size = antenna.__cci_theroetical_character_buffer_size;
        __cci_theroetical_character_buffer = new uint8_t[__cci_theroetical_character_buffer_size];
        std::memcpy(__cci_theroetical_character_buffer, antenna.__cci_theroetical_character_buffer, __cci_theroetical_character_buffer_size);
        __cci_frequency_omni_character_hit_set = antenna.__cci_frequency_omni_character_hit_set;
    }

    CircularDFindAntenna::CircularDFindAntenna(CircularDFindAntenna &&antenna) {
        __antenna_info = std::move(antenna.__antenna_info);

        if (__cci_character_buffer) {
            delete[] __cci_character_buffer;
        }
        __cci_character_buffer = antenna.__cci_character_buffer;
        __cci_character_buffer_size = antenna.__cci_character_buffer_size;
        antenna.__cci_character_buffer = nullptr;
        antenna.__cci_character_buffer_size = 0;

        if (__cci_theroetical_character_buffer) {
            delete[] __cci_theroetical_character_buffer;
        }
        __cci_theroetical_character_buffer = antenna.__cci_theroetical_character_buffer;
        __cci_theroetical_character_buffer_size = antenna.__cci_theroetical_character_buffer_size;
        antenna.__cci_theroetical_character_buffer = nullptr;
        antenna.__cci_theroetical_character_buffer_size = 0;
        __cci_frequency_omni_character_hit_set = std::move(antenna.__cci_frequency_omni_character_hit_set);
    }

    CircularDFindAntenna &CircularDFindAntenna::operator=(const CircularDFindAntenna &antenna) {
        if (this != &antenna) {

            auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
            __antenna_info.reset(new CircularDFindAntennaInfo(*circular_antenna_info));

            if (__cci_character_buffer) {
                delete[] __cci_character_buffer;
            }
            __cci_character_buffer_size = antenna.__cci_character_buffer_size;
            __cci_character_buffer = new uint8_t[__cci_character_buffer_size];
            std::memcpy(__cci_character_buffer, antenna.__cci_character_buffer, __cci_character_buffer_size);

            if (__cci_theroetical_character_buffer) {
                delete[] __cci_theroetical_character_buffer;
            }
            __cci_theroetical_character_buffer_size = antenna.__cci_theroetical_character_buffer_size;
            __cci_theroetical_character_buffer = new uint8_t[__cci_theroetical_character_buffer_size];
            std::memcpy(__cci_theroetical_character_buffer, antenna.__cci_theroetical_character_buffer, __cci_theroetical_character_buffer_size);
            __cci_frequency_omni_character_hit_set = antenna.__cci_frequency_omni_character_hit_set;
        }
        return *this;
    }

    CircularDFindAntenna &CircularDFindAntenna::operator=(CircularDFindAntenna &&antenna) {
        if (this != &antenna) {
            __antenna_info = std::move(antenna.__antenna_info);

            if (__cci_character_buffer) {
                delete[] __cci_character_buffer;
            }
            __cci_character_buffer = antenna.__cci_character_buffer;
            __cci_character_buffer_size = antenna.__cci_character_buffer_size;
            antenna.__cci_character_buffer = nullptr;
            antenna.__cci_character_buffer_size = 0;

            if (__cci_theroetical_character_buffer) {
                delete[] __cci_theroetical_character_buffer;
            }
            __cci_theroetical_character_buffer = antenna.__cci_theroetical_character_buffer;
            __cci_theroetical_character_buffer_size = antenna.__cci_theroetical_character_buffer_size;
            antenna.__cci_theroetical_character_buffer = nullptr;
            antenna.__cci_theroetical_character_buffer_size = 0;
            __cci_frequency_omni_character_hit_set = std::move(antenna.__cci_frequency_omni_character_hit_set);
        }
        return *this;
    }

    bool CircularDFindAntenna::get_antenna_aperture(float &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = circular_antenna_info->aperture;
        return true;
    }

    bool CircularDFindAntenna::get_antenna_angle_offset_zero(float &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = circular_antenna_info->angle_offset_zero;
        return false;
    }

    bool CircularDFindAntenna::get_antenna_input_channel_count(uint32_t &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = circular_antenna_info->input_channel_count;
        return true;
    }

    bool CircularDFindAntenna::get_antenna_array_element_count(uint32_t &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = circular_antenna_info->antenna_array_element_count;
        return true;
    }

    bool CircularDFindAntenna::get_dfind_group_count(uint32_t &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        if (circular_antenna_info->input_channel_count == 2) {
            switch (circular_antenna_info->antenna_array_element_count) {
            case 5:
                value = 5;
                return true;
            case 7:
                value = 7;
                return true;
            case 9:
                value = 9;
                return true;
            default:
                return false;
            }
        } else if (circular_antenna_info->input_channel_count == 3) {
            if (circular_antenna_info->antenna_array_element_count == 9) {
                value = 12;
                return true;
            } else {
                return false;
            }
        } else if (circular_antenna_info->input_channel_count == 5) {
            if (circular_antenna_info->antenna_array_element_count == 5) {
                value = 1;
                return true;
            }
            return false;
        } else if (circular_antenna_info->input_channel_count == 7) {
            if (circular_antenna_info->antenna_array_element_count == 7) {
                value = 1;
                return true;
            }
            return false;
        } else if (circular_antenna_info->input_channel_count == 9) {
            if (circular_antenna_info->antenna_array_element_count == 9) {
                value = 1;
                return true;
            }
            return false;
        }

        return false;
    }

    bool CircularDFindAntenna::get_dfind_frequency_step(uint64_t &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = circular_antenna_info->calibration_frequency_step;
        return true;
    }

    bool CircularDFindAntenna::get_dfind_h_angle_step(uint32_t &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = circular_antenna_info->calibration_h_angle_step;
        return true;
    }

    bool CircularDFindAntenna::get_dfind_h_angle_count(uint32_t &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = 360 / circular_antenna_info->calibration_v_angle_step;
        return true;
    }

    bool CircularDFindAntenna::get_dfind_v_angle_step(uint32_t &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = circular_antenna_info->calibration_v_angle_step;
        return true;
    }

    bool CircularDFindAntenna::get_dfind_v_angle_count(uint32_t &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = 90 / circular_antenna_info->calibration_v_angle_step;
        return true;
    }

    bool CircularDFindAntenna::get_dfind_baseline(DFindBaseline &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        value = circular_antenna_info->dfind_baseline;
        return true;
    }

    bool CircularDFindAntenna::switch_on(const SwitchExtension &switch_extension) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        auto on_code_length = circular_antenna_info->on_code.size();
        auto temp_array = std::make_unique<int[]>(on_code_length);
        for (std::size_t index = 0; index < on_code_length; ++index) {
            temp_array[index] = circular_antenna_info->on_code[index];
        }

        return switch_extension.send_antenna_code(0, AntennaType::DirectionFinding, temp_array.get(), static_cast<uint32_t>(on_code_length));
    }

    bool CircularDFindAntenna::switch_off(const SwitchExtension &switch_extension) {
        if (!__antenna_info) {
            return false;
        }

        // auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        // int temp_off_code = circular_antenna_info->off_code;
        // return switch_extension.send_antenna_code(0, AntennaType::DirectionFinding, &temp_off_code, 1);
        return true;
    }

    bool CircularDFindAntenna::get_character_count_per_angle_per_frequency(uint32_t &value) {
        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        if (circular_antenna_info->input_channel_count == 2) {
            switch (circular_antenna_info->antenna_array_element_count) {
            case 5:
                value = 10;
                return true;
            case 7:
                value = 21;
                return true;
            case 9:
                value = 36;
                return true;
            default:
                return false;
            }
        } else if (circular_antenna_info->input_channel_count == 3) {
            if (circular_antenna_info->antenna_array_element_count == 9) {
                value = 36;
                return true;
            } else {
                return false;
            }
        } else if (circular_antenna_info->input_channel_count == 5) {
            if (circular_antenna_info->antenna_array_element_count == 5) {
                value = 10;
                return true;
            }
            return false;
        } else if (circular_antenna_info->input_channel_count == 7) {
            if (circular_antenna_info->antenna_array_element_count == 7) {
                value = 21;
                return true;
            }
            return false;
        } else if (circular_antenna_info->input_channel_count == 9) {
            if (circular_antenna_info->antenna_array_element_count == 9) {
                value = 36;
                return true;
            }
            return false;
        }

        return false;
    }

    bool CircularDFindAntenna::read_character(uint64_t frequency, float *character, uint32_t character_length, uint32_t &read_character_length, bool theoretical_dfind) {
        read_character_length = 0;
        if (!character || character_length <= 0) {
            return false;
        }

        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        if (frequency < circular_antenna_info->minimum_frequency || frequency > circular_antenna_info->maximum_frequency || circular_antenna_info->calibration_frequency_step <= 0 || circular_antenna_info->calibration_h_angle_step <= 0 || circular_antenna_info->calibration_v_angle_step <= 0) {
            return false;
        }

        auto h_angle_count = 360 / circular_antenna_info->calibration_h_angle_step;
        auto v_angle_count = 90 / circular_antenna_info->calibration_v_angle_step;
        auto frequency_index = theoretical_dfind ? ((frequency - circular_antenna_info->minimum_frequency) / 1000000) : ((frequency - circular_antenna_info->minimum_frequency) / circular_antenna_info->calibration_frequency_step);
        uint32_t character_count_per_angle_per_frequency = 0;
        get_character_count_per_angle_per_frequency(character_count_per_angle_per_frequency);
        auto h_character_count_per_frequency = character_count_per_angle_per_frequency * h_angle_count;
        auto omni_character_count_per_frequency = h_character_count_per_frequency * v_angle_count;
        if (character_length >= omni_character_count_per_frequency) {
            read_character_length = omni_character_count_per_frequency;
        } else {
            read_character_length = 0;
            return false;
        }

        auto index = (frequency_index * read_character_length) * sizeof(float);
        auto frequency_in_mhz = static_cast<uint64_t>(frequency / 1e6);

        if (theoretical_dfind) {
            if (__cci_frequency_omni_character_hit_set.count(frequency_in_mhz)) {
                std::memcpy(character, __cci_theroetical_character_buffer + index, read_character_length * sizeof(float));
                return true;
            }
            auto temp_frequency_in_hz = static_cast<uint64_t>(frequency_in_mhz * 1e6);
            if (circular_antenna_info->input_channel_count == 2) {
                switch (circular_antenna_info->antenna_array_element_count) {
                case 5:
                    get_theory_phase_diffs_set_from_duplex_chan_with_five_ant_elem(character, character_count_per_angle_per_frequency, temp_frequency_in_hz, circular_antenna_info->aperture, h_angle_count);
                    break;
                case 7:
                    break;
                case 9:
                    get_theory_phase_diffs_set_from_duplex_chan_with_nine_ant_elem(character, character_count_per_angle_per_frequency, temp_frequency_in_hz, circular_antenna_info->aperture, h_angle_count);
                    break;
                default:
                    break;
                }
            } else if (circular_antenna_info->input_channel_count == 3) {
                if (circular_antenna_info->antenna_array_element_count == 9) {
                    get_theory_phase_diffs_set_from_triple_chan_with_nine_ant_elem(character, character_count_per_angle_per_frequency, temp_frequency_in_hz, circular_antenna_info->aperture, h_angle_count);
                } else {
                    // TODO: any other antenna array element count?
                    return false;
                }
            } else if (circular_antenna_info->input_channel_count == 5) {
                if (circular_antenna_info->antenna_array_element_count == 5) {
                    get_theory_phase_diffs_set_from_five_chan(character, character_count_per_angle_per_frequency, temp_frequency_in_hz, circular_antenna_info->aperture, h_angle_count);
                } else {
                    // TODO: any other antenna array element count?
                    return false;
                }
            } else if (circular_antenna_info->input_channel_count == 7) {
                if (circular_antenna_info->antenna_array_element_count == 7) {
                    // TODO: TBD, not implemented yet!!!
                    return false;
                } else {
                    // TODO: any other antenna array element count?
                    return false;
                }
            } else if (circular_antenna_info->input_channel_count == 9) {
                if (circular_antenna_info->antenna_array_element_count == 9) {
                    get_theory_phase_diffs_set_from_nine_chan(character, character_count_per_angle_per_frequency, temp_frequency_in_hz, circular_antenna_info->aperture, h_angle_count);
                } else {
                    // TODO: any other antenna array element count?
                    return false;
                }
            } else {
                return false;
            }
            std::memcpy(__cci_theroetical_character_buffer + index, character, read_character_length * sizeof(float));
            __cci_frequency_omni_character_hit_set.insert(frequency_in_mhz);
        } else {
            auto tmp = frequency_in_mhz;
            auto previous = tmp;
            auto next = tmp;
            auto minimum_frequency_in_mhz = static_cast<uint64_t>(circular_antenna_info->minimum_frequency / 1e6);
            auto maximum_frequency_in_mhz = static_cast<uint64_t>(circular_antenna_info->maximum_frequency / 1e6);
            auto step_frequency_in_mhz = static_cast<uint64_t>(circular_antenna_info->calibration_frequency_step / 1e6);
            for (auto value = minimum_frequency_in_mhz; value < maximum_frequency_in_mhz; value += step_frequency_in_mhz) {
                if (tmp > value && tmp < value + step_frequency_in_mhz) {
                    previous = value;
                    next = value + step_frequency_in_mhz;
                    break;
                }
            }

            if (tmp > previous && tmp < next) {
                std::unique_ptr<float[]> low_data(new float[omni_character_count_per_frequency]);
                std::unique_ptr<float[]> high_data(new float[omni_character_count_per_frequency]);
                auto low_index = static_cast<uint32_t>((previous - minimum_frequency_in_mhz) * 1.0 / step_frequency_in_mhz);
                auto high_index = static_cast<uint32_t>((next - minimum_frequency_in_mhz) * 1.0 / step_frequency_in_mhz);
                if ((low_index + 1) * omni_character_count_per_frequency * sizeof(float) >= __cci_character_buffer_size ||
                    (high_index + 1) * omni_character_count_per_frequency * sizeof(float) >= __cci_character_buffer_size) {
                    return false;
                }

                std::memcpy(low_data.get(), __cci_character_buffer + low_index * omni_character_count_per_frequency * sizeof(float), omni_character_count_per_frequency * sizeof(float));
                std::memcpy(high_data.get(), __cci_character_buffer + high_index * omni_character_count_per_frequency * sizeof(float), omni_character_count_per_frequency * sizeof(float));

                auto coe = (tmp - previous) * 1.0f / (next - previous);
                for (uint32_t index = 0; index < omni_character_count_per_frequency; ++index) {
                    // get data by linear interpolation
                    // character[index] = low_data[index] * (1 - coe) + high_data[index] * coe;
                    character[index] = get_angle_by_ratio(low_data[index], high_data[index], coe);
                }
            } else {
                if (tmp < minimum_frequency_in_mhz) {
                    tmp = minimum_frequency_in_mhz;
                } else if (tmp > maximum_frequency_in_mhz) {
                    tmp = maximum_frequency_in_mhz;
                }
                auto index = static_cast<uint32_t>((tmp - minimum_frequency_in_mhz) * 1.0 / step_frequency_in_mhz);
                std::memcpy(character, __cci_character_buffer + index * omni_character_count_per_frequency * sizeof(float), omni_character_count_per_frequency * sizeof(float));
            }
        }
        return true;
    }

    bool CircularDFindAntenna::write_character(uint64_t frequency, uint32_t h_angle, uint32_t v_angle, const float *character, uint32_t character_length, uint32_t &written_character_length) {
        written_character_length = 0;
        if (!character || character_length <= 0) {
            return false;
        }

        if (!__antenna_info) {
            return false;
        }

        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        if (frequency < circular_antenna_info->minimum_frequency || frequency > circular_antenna_info->maximum_frequency || circular_antenna_info->calibration_frequency_step <= 0 || circular_antenna_info->calibration_h_angle_step <= 0 || circular_antenna_info->calibration_v_angle_step <= 0) {
            return false;
        }

        if (h_angle % circular_antenna_info->calibration_h_angle_step || v_angle % circular_antenna_info->calibration_v_angle_step) {
            return false;
        }

        auto h_angle_count = 360 / circular_antenna_info->calibration_h_angle_step;
        auto v_angle_count = 90 / circular_antenna_info->calibration_v_angle_step;
        auto frequency_index = (frequency - circular_antenna_info->minimum_frequency) / circular_antenna_info->calibration_frequency_step;
        uint32_t character_count_per_angle_per_frequency = 0;
        get_character_count_per_angle_per_frequency(character_count_per_angle_per_frequency);
        auto h_character_count_per_frequency = character_count_per_angle_per_frequency * h_angle_count;
        auto omni_character_count_per_frequency = h_character_count_per_frequency * v_angle_count;
        auto h_angle_offset = h_angle / circular_antenna_info->calibration_h_angle_step;
        auto v_angle_offset = v_angle / circular_antenna_info->calibration_v_angle_step;
        auto offset_character_in_frequency = v_angle_offset * h_character_count_per_frequency + h_angle_offset * character_count_per_angle_per_frequency;

        if (character_length >= character_count_per_angle_per_frequency) {
            written_character_length = character_count_per_angle_per_frequency;
        } else {
            // indicate that the character is not enough to fill the buffer
            written_character_length = character_length;
            return false;
        }

        auto index = (frequency_index * omni_character_count_per_frequency + offset_character_in_frequency) * sizeof(float);
        std::memcpy(__cci_character_buffer + index, character, written_character_length * sizeof(float));
        return true;
    }

    bool CircularDFindAntenna::flush_character() {
        if (!__cci_character_buffer || __cci_character_buffer_size <= 0) {
            return false;
        }

        if (!__antenna_info) {
            return false;
        }
        auto *circular_antenna_info = static_cast<CircularDFindAntennaInfo *>(__antenna_info.get());
        auto file_name = get_cci_calibration_file(*circular_antenna_info);
        std::ofstream file_(file_name, std::ios::binary);
        try {
            if (file_.is_open()) {
                file_.write(reinterpret_cast<char *>(__cci_character_buffer), __cci_character_buffer_size);
                file_.close();
            } else {
                return false;
            }
        } catch (const std::exception &ex) {
            std::cerr << RED << ex.what() << RESET << std::endl;
            if (file_.is_open()) {
                file_.close();
            }
            return false;
        }

        return true;
    }
}