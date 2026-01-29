#include "duplex_driver.h"
#include "bll/cci_extension.h"
#include "cfg/configurator.h"
#include "misc/mutex_lock.h"
#include "music.h"
#include <memory>
#include <numeric>
#include <set>
#include <tuple>
#include <unordered_set>

using namespace bll;
using namespace cfg;

namespace core {
    DuplexDriver::DuplexDriver(SDR &sdr, AntennaController &antenna_controller)
        : Driver(sdr, antenna_controller) {
    }

    DuplexDriver::~DuplexDriver() {
    }

    bool DuplexDriver::process_dfind(DriverRealtimeState *drs) {
        if (!__measure_data_stream ||
            !drs->is_direction_finding_valid ||
            (__dcp.operation_media_type & MediaType::DFind) == MediaType::None ||
            __dcp.frequency_mode != FrequencyMode::Fixed) {
            return false;
        }

        auto n = static_cast<uint32_t>(std::log2(drs->points_per_channel));
        auto temp_point_count = 1 << n;

        auto indices_in_maximum = std::make_unique<int[]>(drs->dfind_group_count);
        auto result = get_complex_fft_quotient_by_spectra_in_narrow_mode_between_channels_with_multiple_ant_elem(__dap.temp_dfind_buffer.get(), static_cast<int>(drs->dfind_group_count), reinterpret_cast<float *>(drs->temp_compound_c_fft_buffer.get()), indices_in_maximum.get(), temp_point_count * 2, drs->channel_count, drs->antenna_elem_count);
        if (!result) {
            return false;
        }

        auto offset_of_last_index_in_maximum = (drs->dfind_group_count - 1) * drs->channel_count * temp_point_count + indices_in_maximum[drs->dfind_group_count - 1];
        auto first_level = 10 * std::log10(std::norm(drs->temp_compound_c_fft_buffer[indices_in_maximum[0]])) - 20 * std::log10(temp_point_count) + drs->window_coe + drs->attenuation + drs->calibrated_level_of_current_frequency + (drs->sampling_data_type == SamplingDataTypeEx::DF_FFT ? DFIND_IQ_FFT_SWITCH_LEVEL_CALIB : 0);
        auto last_level = 10 * std::log10(std::norm(drs->temp_compound_c_fft_buffer[offset_of_last_index_in_maximum])) - 20 * std::log10(temp_point_count) + drs->window_coe + drs->attenuation + drs->calibrated_level_of_current_frequency + (drs->sampling_data_type == SamplingDataTypeEx::DF_FFT ? DFIND_IQ_FFT_SWITCH_LEVEL_CALIB : 0);
        if (first_level < __dcp.measure_dfind_level_threshold || last_level < __dcp.measure_dfind_level_threshold) {
            return false;
        }

        for (uint32_t index = 0; index < drs->dfind_group_count; ++index) {
            __dap.dfind_buffer[index] += __dap.temp_dfind_buffer[index];
        }
        __dap.dfind_counter++;

        if (__dcp.measure_dfind_mode != DFindMode::Gate && drs->timestamp < __dss.next_dfind_timestamp) {
            return false;
        }

        for (uint32_t index = 0; index < drs->dfind_group_count; ++index) {
            __dap.dfind_buffer[index] /= __dap.dfind_counter;
        }

        std::unique_ptr<float> dst_phase_diffs(new float[drs->dfind_character_count]);
        result = get_complex_argument_in_narrow_mode_from_quotient_between_channels_with_multiple_ant_elem(dst_phase_diffs.get(), drs->dfind_character_count, __dap.dfind_buffer.get(), drs->dfind_group_count, 2, drs->antenna_elem_count);
        if (!result) {
            return false;
        }

        auto theoretical = Configurator::get_instance().get_theoretical_direction_finding(); // get direction finding type from configuration.
        static uint32_t read_character_length = 0;
        uint32_t written_character_length = 0;

        auto spectrum_point_count = static_cast<uint32_t>(1.0 * temp_point_count * drs->bandwidth / drs->sampling_rate + 0.5);
        auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;

        std::unordered_map<uint32_t, uint32_t> index_map;
        for (uint32_t i = 0; i < drs->dfind_group_count; ++i) {
            if (index_map.count(indices_in_maximum[i]) == 0) {
                index_map[indices_in_maximum[i]] = 1;
            } else {
                index_map[indices_in_maximum[i]]++;
            }
        }
        auto index_in_maximum = std::max_element(index_map.begin(), index_map.end(), [](const auto &a, const auto &b) { return a.second < b.second; })->first;

        auto temp_index = 0;
        if (index_in_maximum < spectrum_point_count / 2) {
            temp_index = index_in_maximum + spectrum_point_count / 2;
        } else if (index_in_maximum >= spectrum_start_index) {
            temp_index = index_in_maximum - spectrum_start_index;
        } else {
            return false;
        }

        auto temp_dfind_frequency = drs->frequency - drs->bandwidth / 2 + static_cast<uint64_t>(temp_index * 1.0 * drs->sampling_rate / temp_point_count);
        if (__dcp.calibrating_dfind_character) {
            if (!drs->cci->write_character(drs->frequency, __dcp.current_calibrated_angle_of_dfind_character, 0, dst_phase_diffs.get(), drs->dfind_character_count, written_character_length)) {
                return false;
            }
            if (!drs->cci->read_character(drs->frequency, __dap.dfind_calibration_buffer.get(), drs->dfind_character_count * MAX_CCI_ANGLE_COUNT, read_character_length, false)) {
                return false;
            }
        } else if (temp_dfind_frequency != __dap.dfind_calibration_frequency) {
            if (!drs->cci->read_character(temp_dfind_frequency, __dap.dfind_calibration_buffer.get(), drs->dfind_character_count * MAX_CCI_ANGLE_COUNT, read_character_length, theoretical)) {
                return false;
            }
            __dap.dfind_calibration_frequency = temp_dfind_frequency;
        }

        float angle_offset_zero = 0;
        drs->cci->get_antenna_angle_offset_zero(angle_offset_zero);
        if (__dcp.calibrating_dfind_character || !theoretical) {
            angle_offset_zero = 0;
        }

        float azimuth = -1;
        float quality = 0;
        uint32_t angle_count = read_character_length / drs->dfind_character_count;
        auto index = get_ci_df(&azimuth, &quality, __dap.dfind_correlation_buffer.get(), __dap.dfind_calibration_buffer.get(), dst_phase_diffs.get(), drs->dfind_character_count, angle_count);

        if (static_cast<uint16_t>(quality * 1000) < static_cast<uint16_t>(__dcp.measure_dfind_quality_threshold * 10)) {
            return false;
        }

        {
            MutexLock lock(__measure_buffer_mutex);

            auto raw_data = reinterpret_cast<RawData *>(__dsd.measure_buffer_rear);
            raw_data->tag = static_cast<uint32_t>(MediaType::DFind);
            raw_data->version = sizeof(RawDFind);
            raw_data->timestamp_seconds = drs->system_timestamp_seconds;
            raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
            raw_data->ddc_count = 0;
            raw_data->ddc_index = 0;
            raw_data->size = sizeof(RawData) + sizeof(RawData);

            auto dfind_data = reinterpret_cast<RawDFind *>(raw_data->data);
            dfind_data->frequency = drs->frequency;
            dfind_data->bandwidth = drs->bandwidth;
            dfind_data->level = static_cast<int16_t>(first_level * 10);
            dfind_data->azimuth = static_cast<int16_t>(std::fmod(azimuth + angle_offset_zero + 360, 360) * 10);
            dfind_data->quality = static_cast<int16_t>(quality * 1000);
            switch (drs->dfind_group_count) {
            case 5:
                dfind_data->cci_method = CCIMethod::CCI_2_5;
                break;
            case 7:
                dfind_data->cci_method = CCIMethod::CCI_2_7;
                break;
            case 9:
                dfind_data->cci_method = CCIMethod::CCI_2_9;
                break;
            default:
                dfind_data->cci_method = CCIMethod::None;
                break;
            }

            auto ex_character_transformed = reinterpret_cast<uint16_t *>(dfind_data->extra_data);
            auto ex_group_count = reinterpret_cast<uint16_t *>(dfind_data->extra_data + sizeof(uint16_t));
            auto ex_character_count = reinterpret_cast<uint16_t *>(dfind_data->extra_data + sizeof(uint16_t) * 2);
            auto ex_angle_count = reinterpret_cast<uint16_t *>(dfind_data->extra_data + sizeof(uint16_t) * 3);
            auto ex_raw_characters = reinterpret_cast<float *>(dfind_data->extra_data + sizeof(uint16_t) * 4);
            auto ex_received_characters = reinterpret_cast<float *>(dfind_data->extra_data + sizeof(uint16_t) * 4 + sizeof(float) * drs->dfind_group_count);
            auto ex_sample_characters = reinterpret_cast<float *>(dfind_data->extra_data + sizeof(uint16_t) * 4 + sizeof(float) * drs->dfind_group_count + sizeof(float) * drs->dfind_character_count);
            auto ex_correlations = reinterpret_cast<int16_t *>(dfind_data->extra_data + sizeof(uint16_t) * 4 + sizeof(float) * drs->dfind_group_count + sizeof(float) * drs->dfind_character_count * 2);

            dfind_data->extra_size = sizeof(uint16_t) * 4 + sizeof(float) * drs->dfind_group_count + sizeof(float) * drs->dfind_character_count * 2 + sizeof(int16_t) * angle_count;
            raw_data->size += dfind_data->extra_size;

            *ex_character_transformed = 1;
            *ex_group_count = drs->dfind_group_count;
            *ex_character_count = drs->dfind_character_count;
            *ex_angle_count = angle_count;
            for (uint32_t i = 0; i < drs->dfind_group_count; ++i) {
                ex_raw_characters[i] = std::atan2(__dap.dfind_buffer[i].imag(), __dap.dfind_buffer[i].real());
            }
            std::memcpy(ex_received_characters, dst_phase_diffs.get(), sizeof(float) * drs->dfind_character_count);
            std::memcpy(ex_sample_characters, __dap.dfind_calibration_buffer.get() + index * drs->dfind_character_count, sizeof(float) * drs->dfind_character_count);
            for (uint32_t i = 0; i < angle_count; i++) {
                ex_correlations[i] = static_cast<int16_t>(__dap.dfind_correlation_buffer[i] * 1000);
            }

            auto header = reinterpret_cast<RawDataHeader *>(__dsd.measure_buffer_front.get());
            header->data_count++;
            __dsd.measure_buffer_rear += raw_data->size;
        }

        __dap.dfind_counter = 0;
        std::memset(__dap.temp_dfind_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * sizeof(std::complex<float>));
        std::memset(__dap.dfind_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * sizeof(std::complex<float>));

        return true;
    }

    bool DuplexDriver::process_dfpan(DriverRealtimeState *drs) {
        if (!__measure_data_stream ||
            !drs->is_direction_finding_valid ||
            (__dcp.operation_media_type & MediaType::DFPan) == MediaType::None ||
            __dcp.frequency_mode != FrequencyMode::Fixed) {
            return false;
        }

        auto n = static_cast<uint32_t>(std::log2(drs->points_per_channel));
        auto temp_point_count = static_cast<uint32_t>(1 << n);
        auto result = get_complex_fft_quotient_by_spectra_in_wide_mode_between_channels_with_multiple_ant_elem(__dap.temp_dfpan_buffer.get(), static_cast<int>(drs->dfind_group_count), reinterpret_cast<float *>(drs->temp_compound_c_fft_buffer.get()), temp_point_count * 2, drs->channel_count, drs->antenna_elem_count);
        if (!result) {
            return false;
        }

        auto coe = -20 * std::log10(temp_point_count) + drs->window_coe + drs->attenuation + drs->calibrated_level_of_current_frequency + (drs->sampling_data_type == SamplingDataTypeEx::DF_FFT ? DFIND_IQ_FFT_SWITCH_LEVEL_CALIB : 0);
        auto offset = (drs->dfind_group_count - 1) * drs->channel_count * temp_point_count;
        for (uint32_t i = 0; i < temp_point_count; ++i) {
            __dap.spectrum_buffer[i] = 10 * std::log10(std::norm(drs->temp_compound_c_fft_buffer[i])) + coe;
            __dap.spectrum_buffer[temp_point_count + i] = 10 * std::log10(std::norm(drs->temp_compound_c_fft_buffer[offset + i])) + coe;
            if (__dap.spectrum_buffer[i] < __dcp.measure_dfind_level_threshold || __dap.spectrum_buffer[temp_point_count + i] < __dcp.measure_dfind_level_threshold) {
                continue;
            }
            for (uint32_t j = 0; j < drs->dfind_group_count; ++j) {
                __dap.dfpan_buffer[i * drs->dfind_group_count + j] += __dap.temp_dfpan_buffer[i * drs->dfind_group_count + j];
            }
            __dap.dfpan_counter[i]++;
        }
        __dap.spectrum_counter = 1;

        auto spectrum_point_count = static_cast<uint32_t>(1.0 * temp_point_count * drs->bandwidth / drs->sampling_rate + 0.5);
        auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;

        MutexLock lock(__measure_buffer_mutex);

        auto raw_data = reinterpret_cast<RawData *>(__dsd.measure_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::DFPan);
        raw_data->version = sizeof(RawDFPan);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;
        raw_data->size = sizeof(RawData) + sizeof(RawDFPan) + sizeof(int16_t) * spectrum_point_count * 3;

        auto dfpan_data = reinterpret_cast<RawDFPan *>(raw_data->data);
        dfpan_data->frequency = drs->frequency;
        dfpan_data->bandwidth = drs->bandwidth;
        switch (drs->dfind_group_count) {
        case 5:
            dfpan_data->cci_method = CCIMethod::CCI_2_5;
            break;
        case 7:
            dfpan_data->cci_method = CCIMethod::CCI_2_7;
            break;
        case 9:
            dfpan_data->cci_method = CCIMethod::CCI_2_9;
            break;
        default:
            dfpan_data->cci_method = CCIMethod::None;
            break;
        }
        dfpan_data->data_count = spectrum_point_count;
        dfpan_data->signal_count = 0;

        auto spectra = reinterpret_cast<int16_t *>(dfpan_data->data_collection);
        auto azimuths = reinterpret_cast<int16_t *>(dfpan_data->data_collection) + spectrum_point_count;
        auto qualities = reinterpret_cast<int16_t *>(dfpan_data->data_collection) + spectrum_point_count * 2;
        auto signals = reinterpret_cast<uint32_t *>(reinterpret_cast<int16_t *>(dfpan_data->data_collection) + spectrum_point_count * 3);

        auto last_spectra = std::make_unique<int16_t[]>(spectrum_point_count);

        for (uint32_t index = 0; index < spectrum_point_count; ++index) {
            spectra[index] = static_cast<int16_t>(10 * (__dap.spectrum_buffer[(spectrum_start_index + index) % temp_point_count] / __dap.spectrum_counter));
            last_spectra[index] = static_cast<int16_t>(10 * (__dap.spectrum_buffer[temp_point_count + (spectrum_start_index + index) % temp_point_count] / __dap.spectrum_counter));
            azimuths[index] = -1;
            qualities[index] = 0;
        }

        if (drs->ongoing_pan_dfinding_measuring) {
            auto header = reinterpret_cast<RawDataHeader *>(__dsd.measure_buffer_front.get());
            header->data_count++;
            __dsd.measure_buffer_rear += raw_data->size;
            return false;
        }

        for (uint32_t i = 0; i < temp_point_count; ++i) {
            for (uint32_t j = 0; j < drs->dfind_group_count; ++j) {
                __dap.dfpan_buffer[i * drs->dfind_group_count + j] /= (__dap.dfpan_counter[i] == 0 ? 1 : __dap.dfpan_counter[i]);
            }
        }
        std::unique_ptr<float> dst_phase_diffs(new float[drs->dfind_character_count * temp_point_count]);
        result = get_complex_argument_in_wide_mode_from_quotient_between_channels_with_multiple_ant_elem(dst_phase_diffs.get(), drs->dfind_character_count, __dap.dfpan_buffer.get(), drs->dfind_group_count, drs->channel_count, drs->antenna_elem_count, temp_point_count);
        if (!result) {
            return false;
        }

        auto theoretical = Configurator::get_instance().get_theoretical_direction_finding(); // get direction finding type from configuration.
        static uint32_t read_character_length = 0;

        float angle_offset_zero = 0;
        drs->cci->get_antenna_angle_offset_zero(angle_offset_zero);
        if (!theoretical) {
            angle_offset_zero = 0;
        }

        auto rbw = static_cast<uint64_t>(1.0 * drs->sampling_rate / temp_point_count);

        if (__dcp.measure_signal) {
            // direction finding for each valid signal.
            std::list<std::vector<uint32_t>> indexed_signal_list;
            get_indexed_signal_list_from_paired_spectra(indexed_signal_list, drs->frequency - drs->bandwidth / 2, spectra, last_spectra.get(), spectrum_point_count, __dcp.measure_signal_auto_threshold, static_cast<int16_t>(__dcp.measure_signal_threshold * 10), static_cast<int16_t>(__dcp.measure_dfind_level_threshold * 10), static_cast<int16_t>(__dcp.measure_signal_threshold_tolerance * 10), rbw, __dcp.measure_signal_concatenated_bandwidth, __dcp.measure_signal_minimum_bandwidth, __dcp.measure_signal_maximum_bandwidth);
            std::list<uint32_t> signal_index_list_width_max_level;
            for (auto indexed_signal_iter = indexed_signal_list.begin(); indexed_signal_iter != indexed_signal_list.end(); indexed_signal_iter++) {

                std::vector<int16_t> first_temp_spectra;
                std::vector<int16_t> last_temp_spectra;
                for (auto index : *indexed_signal_iter) {
                    first_temp_spectra.push_back(spectra[index]);
                    last_temp_spectra.push_back(last_spectra[index]);
                }
                auto temp_indices = find_n_min_diff_max_sum_indices(first_temp_spectra, last_temp_spectra, static_cast<int16_t>(200));
                uint32_t index_counter = 0;
                for (auto index : temp_indices) {
                    if (spectra[(*indexed_signal_iter)[index]] >= 10 * __dcp.measure_dfind_level_threshold &&
                        last_spectra[(*indexed_signal_iter)[index]] >= 10 * __dcp.measure_dfind_level_threshold) {
                        signal_index_list_width_max_level.push_back((*indexed_signal_iter)[index]);
                        index_counter++;
                    }
                    if (index_counter >= 10) {
                        break;
                    }
                }

                // {
                //     auto bandwidth_count = *(indexed_signal_iter->end() - 1) - *(indexed_signal_iter->begin());
                //     auto bandwidth = bandwidth_count * rbw;
                //     auto signal_center_frequency_index = (*(indexed_signal_iter->end() - 1) + *(indexed_signal_iter->begin())) / 2;
                //     auto signal_center_frequency = drs->frequency + static_cast<int32_t>(signal_center_frequency_index - spectrum_point_count / 2) * rbw;
                //     std::cout << GREEN << "center frequency: " << signal_center_frequency / 1e6 << "MHz"
                //               << ", bandwidth: " << bandwidth / 1e3 << "kHz" << RESET << std::endl;
                // }

                signals[dfpan_data->signal_count * 2] = *(indexed_signal_iter->begin());
                signals[dfpan_data->signal_count * 2 + 1] = *(indexed_signal_iter->end() - 1);
                dfpan_data->signal_count++;
            }
            // std::vector<std::tuple<uint32_t, int16_t>> available_signal_index_list;
            for (auto i : signal_index_list_width_max_level) {
                if (spectra[i] < __dcp.measure_dfind_level_threshold * 10) {
                    continue;
                }

                auto temp_dfind_frequency = drs->frequency - drs->bandwidth / 2 + i * rbw;
                if (!drs->cci->read_character(temp_dfind_frequency, __dap.dfind_calibration_buffer.get(), drs->dfind_character_count * MAX_CCI_ANGLE_COUNT, read_character_length, theoretical)) {
                    continue;
                }

                float azimuth = -1;
                float quality = 0;
                uint32_t angle_count = read_character_length / drs->dfind_character_count;
                get_ci_df(&azimuth, &quality, __dap.dfind_correlation_buffer.get(), __dap.dfind_calibration_buffer.get(), dst_phase_diffs.get() + ((spectrum_start_index + i) % temp_point_count) * drs->dfind_character_count, drs->dfind_character_count, angle_count);
                if (static_cast<uint16_t>(quality * 1000) < static_cast<uint16_t>(__dcp.measure_dfind_quality_threshold * 10)) {
                    continue;
                }
                azimuths[i] = static_cast<int16_t>(std::fmod(azimuth + angle_offset_zero + 360, 360) * 10);
                qualities[i] = static_cast<int16_t>(quality * 1000);

                // available_signal_index_list.emplace_back(i, azimuths[i] > 1800 ? (azimuths[i] - 3600) : azimuths[i]);
            }
            // if (available_signal_index_list.size() > 0) {
            //     double sum_azimuth = 0;
            //     for (const auto &item : available_signal_index_list) {
            //         sum_azimuth += std::get<1>(item);
            //     }
            //     auto mean_azimuth = sum_azimuth / available_signal_index_list.size();

            //     double variance = 0;
            //     for (const auto &item : available_signal_index_list) {
            //         variance += std::pow(std::get<1>(item) - mean_azimuth, 2);
            //     }
            //     auto standard_deviation = std::sqrt(variance / available_signal_index_list.size());

            //     if (standard_deviation > 500) {
            //         for (const auto &item : available_signal_index_list) {
            //             azimuths[std::get<0>(item)] = -1;
            //         }
            //         std::cout << YELLOW << "standard deviation: " << standard_deviation << RESET << std::endl;
            //     } else {
            //         for (const auto &item : available_signal_index_list) {
            //             if (standard_deviation > 0 && ::fabs(std::get<1>(item) - mean_azimuth) > 1.5 * standard_deviation) {
            //                 azimuths[std::get<0>(item)] = -1;
            //             }
            //         }
            //     }
            // }

        } else {
            // direction finding for each spectrum point.
            for (uint32_t i = 0; i < spectrum_point_count; ++i) {
                if (spectra[i] < __dcp.measure_dfind_level_threshold * 10) {
                    continue;
                }

                auto frequency = drs->frequency - drs->bandwidth / 2 + i * drs->bandwidth / spectrum_point_count;
                if (!drs->cci->read_character(frequency, __dap.dfind_calibration_buffer.get(), drs->dfind_character_count * MAX_CCI_ANGLE_COUNT, read_character_length, theoretical)) {
                    continue;
                }

                float azimuth = -1;
                float quality = 0;
                uint32_t angle_count = read_character_length / drs->dfind_character_count;
                get_ci_df(&azimuth, &quality, __dap.dfind_correlation_buffer.get(), __dap.dfind_calibration_buffer.get(), dst_phase_diffs.get() + ((spectrum_start_index + i) % temp_point_count) * drs->dfind_character_count, drs->dfind_character_count, angle_count);
                if (static_cast<uint16_t>(quality * 1000) < static_cast<uint16_t>(__dcp.measure_dfind_quality_threshold * 10)) {
                    continue;
                }

                azimuths[i] = static_cast<int16_t>(std::fmod(azimuth + angle_offset_zero + 360, 360) * 10);
                qualities[i] = static_cast<int16_t>(quality * 1000);
            }
        }

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.measure_buffer_front.get());
        header->data_count++;
        raw_data->size += sizeof(uint32_t) * dfpan_data->signal_count * 2;
        __dsd.measure_buffer_rear += raw_data->size;

        __dap.spectrum_counter = 0;
        std::memset(__dap.spectrum_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT * MAX_SAMPLING_CHANNEL_COUNT);

        std::memset(__dap.dfpan_counter.get(), 0, sizeof(uint32_t) * MAX_DFIND_SAMPLING_COUNT);
        std::memset(__dap.temp_dfpan_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT * sizeof(std::complex<float>));
        std::memset(__dap.dfpan_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT * sizeof(std::complex<float>));

        return true;
    }

    bool DuplexDriver::process_dfscan(DriverRealtimeState *drs) {
        if (!__scan_data_stream ||
            (__dcp.operation_media_type & MediaType::DFScan) == MediaType::None ||
            __dcp.frequency_mode != FrequencyMode::DFScan ||
            !drs->is_direction_finding_valid) {
            return false;
        }

        auto n = static_cast<uint32_t>(std::log2(drs->points_per_channel));
        auto temp_point_count = static_cast<uint32_t>(1 << n);
        auto result = get_complex_fft_quotient_by_spectra_in_wide_mode_between_channels_with_multiple_ant_elem(__dap.temp_dfpan_buffer.get(), static_cast<int>(drs->dfind_group_count), reinterpret_cast<float *>(drs->temp_compound_c_fft_buffer.get()), temp_point_count * 2, drs->channel_count, drs->antenna_elem_count);
        if (!result) {
            return false;
        }

        auto coe = -20 * std::log10(temp_point_count) + drs->window_coe + drs->attenuation + drs->calibrated_level_of_current_frequency + (drs->sampling_data_type == SamplingDataTypeEx::DF_FFT ? DFIND_IQ_FFT_SWITCH_LEVEL_CALIB : 0);
        auto offset = (drs->dfind_group_count - 1) * drs->channel_count * temp_point_count;
        for (uint32_t i = 0; i < temp_point_count; ++i) {
            __dap.spectrum_buffer[i] = 10 * std::log10(std::norm(drs->temp_compound_c_fft_buffer[i])) + coe;
            __dap.spectrum_buffer[temp_point_count + i] = 10 * std::log10(std::norm(drs->temp_compound_c_fft_buffer[offset + i])) + coe;
            if (__dap.spectrum_buffer[i] < __dcp.measure_dfind_level_threshold || __dap.spectrum_buffer[temp_point_count + i] < __dcp.measure_dfind_level_threshold) {
                continue;
            }
            for (uint32_t j = 0; j < drs->dfind_group_count; ++j) {
                __dap.dfpan_buffer[i * drs->dfind_group_count + j] += __dap.temp_dfpan_buffer[i * drs->dfind_group_count + j];
            }
            __dap.dfpan_counter[i]++;
        }
        __dap.spectrum_counter = 1;

        auto spectrum_point_count = static_cast<uint32_t>(1.0 * temp_point_count * drs->bandwidth / drs->sampling_rate + 0.5);
        auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;

        auto rbw = 1.0 * drs->sampling_rate / temp_point_count;
        if (drs->frequency + __dcp.sampling_step / 2 >= __dcp.stop_frequency) {
            if (drs->frequency >= static_cast<int64_t>(__dcp.stop_frequency)) {
                spectrum_point_count = static_cast<uint32_t>(std::fmod(__dcp.stop_frequency - __dcp.start_frequency, __dcp.sampling_step) / rbw + 1);
                spectrum_start_index = temp_point_count - spectrum_point_count + 1;
            } else {
                spectrum_point_count = spectrum_point_count / 2 + static_cast<uint32_t>((__dcp.stop_frequency - drs->frequency) / rbw + 1);
            }
        }

        auto raw_data = reinterpret_cast<RawData *>(__dsd.scan_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::DFScan);
        raw_data->version = sizeof(RawDFScan);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;
        raw_data->size = sizeof(RawData) + sizeof(RawDFScan) + sizeof(int16_t) * spectrum_point_count * 3;

        auto dfscan_data = reinterpret_cast<RawDFScan *>(raw_data->data);
        dfscan_data->segment_index = drs->scan_segment_index;
        dfscan_data->start_frequency = __dcp.start_frequency;
        dfscan_data->stop_frequency = __dcp.stop_frequency;
        dfscan_data->step_frequency = static_cast<uint64_t>(rbw);
        dfscan_data->total_count = static_cast<uint32_t>((__dcp.stop_frequency - __dcp.start_frequency) / rbw + 1);
        dfscan_data->offset = static_cast<uint32_t>(drs->scan_point_index * drs->bandwidth / rbw);
        dfscan_data->data_count = spectrum_point_count;
        dfscan_data->signal_count = 0;

        auto spectra = reinterpret_cast<int16_t *>(dfscan_data->data_collection);
        auto azimuths = reinterpret_cast<int16_t *>(dfscan_data->data_collection) + spectrum_point_count;
        auto qualities = reinterpret_cast<int16_t *>(dfscan_data->data_collection) + spectrum_point_count * 2;
        auto signals = reinterpret_cast<uint32_t *>(reinterpret_cast<int16_t *>(dfscan_data->data_collection) + spectrum_point_count * 3);

        auto last_spectra = std::make_unique<int16_t[]>(spectrum_point_count);

        for (uint32_t index = 0; index < spectrum_point_count; ++index) {
            spectra[index] = static_cast<int16_t>(10 * (__dap.spectrum_buffer[(spectrum_start_index + index) % temp_point_count] / __dap.spectrum_counter));
            last_spectra[index] = static_cast<int16_t>(10 * (__dap.spectrum_buffer[temp_point_count + (spectrum_start_index + index) % temp_point_count] / __dap.spectrum_counter));
            azimuths[index] = -1;
            qualities[index] = 0;
        }

        if (drs->ongoing_pan_dfinding_measuring) {
            auto header = reinterpret_cast<RawDataHeader *>(__dsd.scan_buffer_front.get());
            header->data_count++;
            __dsd.scan_buffer_rear += raw_data->size;
            return true;
        }

        for (uint32_t i = 0; i < temp_point_count; ++i) {
            for (uint32_t j = 0; j < drs->dfind_group_count; ++j) {
                __dap.dfpan_buffer[i * drs->dfind_group_count + j] /= (__dap.dfpan_counter[i] == 0 ? 1 : __dap.dfpan_counter[i]);
            }
        }

        std::unique_ptr<float> dst_phase_diffs(new float[drs->dfind_character_count * temp_point_count]);
        result = get_complex_argument_in_wide_mode_from_quotient_between_channels_with_multiple_ant_elem(dst_phase_diffs.get(), drs->dfind_character_count, __dap.dfpan_buffer.get(), drs->dfind_group_count, drs->channel_count, drs->antenna_elem_count, temp_point_count);
        if (!result) {
            return false;
        }

        auto theoretical = Configurator::get_instance().get_theoretical_direction_finding(); // get direction finding type from configuration.
        static uint32_t read_character_length = 0;

        float angle_offset_zero = 0;
        drs->cci->get_antenna_angle_offset_zero(angle_offset_zero);
        if (!theoretical) {
            angle_offset_zero = 0;
        }

        if (__dcp.measure_signal) {
            // direction finding for each valid signal.
            std::list<std::vector<uint32_t>> indexed_signal_list;
            get_indexed_signal_list_from_paired_spectra(indexed_signal_list, drs->frequency - drs->bandwidth / 2, spectra, last_spectra.get(), spectrum_point_count, __dcp.measure_signal_auto_threshold, static_cast<int16_t>(__dcp.measure_signal_threshold * 10), static_cast<int16_t>(__dcp.measure_dfind_level_threshold * 10), static_cast<int16_t>(__dcp.measure_signal_threshold_tolerance * 10), static_cast<uint64_t>(rbw), __dcp.measure_signal_concatenated_bandwidth, __dcp.measure_signal_minimum_bandwidth, __dcp.measure_signal_maximum_bandwidth);
            std::list<uint32_t> signal_index_list_width_max_level;
            for (auto indexed_signal_iter = indexed_signal_list.begin(); indexed_signal_iter != indexed_signal_list.end(); indexed_signal_iter++) {
                std::vector<int16_t> first_temp_spectra;
                std::vector<int16_t> last_temp_spectra;
                for (auto index : *indexed_signal_iter) {
                    first_temp_spectra.push_back(spectra[index]);
                    last_temp_spectra.push_back(last_spectra[index]);
                }
                auto temp_indices = find_n_min_diff_max_sum_indices(first_temp_spectra, last_temp_spectra, static_cast<int16_t>(200));
                uint32_t index_counter = 0;
                for (auto index : temp_indices) {
                    if (spectra[(*indexed_signal_iter)[index]] >= 10 * __dcp.measure_dfind_level_threshold &&
                        last_spectra[(*indexed_signal_iter)[index]] >= 10 * __dcp.measure_dfind_level_threshold) {
                        signal_index_list_width_max_level.push_back((*indexed_signal_iter)[index]);
                        index_counter++;
                    }
                    if (index_counter >= 10) {
                        break;
                    }
                }

                //{
                //    auto bandwidth_count = *(indexed_signal_iter->end() - 1) - *(indexed_signal_iter->begin());
                //    auto bandwidth = bandwidth_count * rbw;
                //    auto signal_center_frequency_index = (*(indexed_signal_iter->end() - 1) + *(indexed_signal_iter->begin())) / 2;
                //    auto signal_center_frequency = drs->frequency + static_cast<int32_t>(signal_center_frequency_index - spectrum_point_count / 2) * rbw;
                //    std::cout << GREEN << "center frequency: " << signal_center_frequency / 1e6 << "MHz"
                //              << ", bandwidth: " << bandwidth / 1e3 << "kHz" << RESET << std::endl;
                //}

                signals[dfscan_data->signal_count * 2] = *(indexed_signal_iter->begin());
                signals[dfscan_data->signal_count * 2 + 1] = *(indexed_signal_iter->end() - 1);
                dfscan_data->signal_count++;
            }
            // std::vector<std::tuple<uint32_t, int16_t>> available_signal_index_list;
            for (auto i : signal_index_list_width_max_level) {
                if (spectra[i] < __dcp.measure_dfind_level_threshold * 10) {
                    continue;
                }

                auto temp_dfind_frequency = static_cast<uint64_t>(drs->frequency - drs->bandwidth / 2 + i * rbw + 0.5);
                if (!drs->cci->read_character(temp_dfind_frequency, __dap.dfind_calibration_buffer.get(), drs->dfind_character_count * MAX_CCI_ANGLE_COUNT, read_character_length, theoretical)) {
                    continue;
                }

                float azimuth = -1;
                float quality = 0;
                uint32_t angle_count = read_character_length / drs->dfind_character_count;
                get_ci_df(&azimuth, &quality, __dap.dfind_correlation_buffer.get(), __dap.dfind_calibration_buffer.get(), dst_phase_diffs.get() + ((spectrum_start_index + i) % temp_point_count) * drs->dfind_character_count, drs->dfind_character_count, angle_count);
                if (static_cast<uint16_t>(quality * 1000) < static_cast<uint16_t>(__dcp.measure_dfind_quality_threshold * 10)) {
                    continue;
                }
                azimuths[i] = static_cast<int16_t>(std::fmod(azimuth + angle_offset_zero + 360, 360) * 10);
                qualities[i] = static_cast<int16_t>(quality * 1000);
                // available_signal_index_list.emplace_back(i, azimuths[i] > 1800 ? (azimuths[i] - 3600) : azimuths[i]);
            }
            // if (available_signal_index_list.size() > 0) {
            //     double sum_azimuth = 0;
            //     for (const auto &item : available_signal_index_list) {
            //         sum_azimuth += std::get<1>(item);
            //     }
            //     auto mean_azimuth = sum_azimuth / available_signal_index_list.size();

            //     double variance = 0;
            //     for (const auto &item : available_signal_index_list) {
            //         variance += std::pow(std::get<1>(item) - mean_azimuth, 2);
            //     }
            //     auto standard_deviation = std::sqrt(variance / available_signal_index_list.size());

            //     if (standard_deviation > 400) {
            //         for (const auto &item : available_signal_index_list) {
            //             azimuths[std::get<0>(item)] = -1;
            //         }
            //         std::cout << YELLOW << "standard deviation: " << standard_deviation << RESET << std::endl;
            //     } else {
            //         for (const auto &item : available_signal_index_list) {
            //             if (standard_deviation > 0 && ::fabs(std::get<1>(item) - mean_azimuth) > 1.5 * standard_deviation) {
            //                 azimuths[std::get<0>(item)] = -1;
            //             }
            //         }
            //     }
            // }
        } else {
            // direction finding for every spectrum point.
            for (uint32_t i = 0; i < spectrum_point_count; ++i) {
                if (spectra[i] < __dcp.measure_dfind_level_threshold * 10 || last_spectra[i] < __dcp.measure_dfind_level_threshold * 10) {
                    continue;
                }

                auto frequency = drs->frequency - drs->bandwidth / 2 + i * drs->bandwidth / spectrum_point_count;
                if (!drs->cci->read_character(frequency, __dap.dfind_calibration_buffer.get(), drs->dfind_character_count * MAX_CCI_ANGLE_COUNT, read_character_length, theoretical)) {
                    continue;
                }

                float azimuth = -1;
                float quality = 0;
                uint32_t angle_count = read_character_length / drs->dfind_character_count;
                get_ci_df(&azimuth, &quality, __dap.dfind_correlation_buffer.get(), __dap.dfind_calibration_buffer.get(), dst_phase_diffs.get() + ((spectrum_start_index + i) % temp_point_count) * drs->dfind_character_count, drs->dfind_character_count, angle_count);
                if (static_cast<uint16_t>(quality * 1000) < static_cast<uint16_t>(__dcp.measure_dfind_quality_threshold * 10)) {
                    continue;
                }
                azimuths[i] = static_cast<int16_t>(std::fmod(azimuth + angle_offset_zero + 360, 360) * 10);
                qualities[i] = static_cast<int16_t>(quality * 1000);
            }
        }

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.scan_buffer_front.get());
        header->data_count++;
        raw_data->size += sizeof(uint32_t) * dfscan_data->signal_count * 2;
        __dsd.scan_buffer_rear += raw_data->size;

        __dap.spectrum_counter = 0;
        std::memset(__dap.spectrum_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT * MAX_SAMPLING_CHANNEL_COUNT);

        std::memset(__dap.dfpan_counter.get(), 0, sizeof(uint32_t) * MAX_DFIND_SAMPLING_COUNT);
        std::memset(__dap.temp_dfpan_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT * sizeof(std::complex<float>));
        std::memset(__dap.dfpan_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT * sizeof(std::complex<float>));

        return true;
    }
}