/**
 * @file utils.h
 * @author Chen Peng
 * @brief Miscilaneous utilities for general use.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef MISC_UTILS_H__
#define MISC_UTILS_H__

#include "bll/common_enum.h"
#include "bll/common_macro.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include <list>
#include <memory>
#include <numeric>
#include <string>
#include <tuple>
#include <vector>

using namespace bll;

namespace misc {
    std::string generate_uuid();
    bool is_valid_uuid(const std::string &value);
    bool is_empty_uuid(const std::string &value);

    void trim_left_whitespace(std::string &value);
    void trim_right_whitespace(std::string &value);
    void trim_whitespace(std::string &value);

    void split(std::vector<std::string> &result, const std::string &value, const std::string &delimiter, bool append_empty = false);

    std::string to_base64(uint8_t *data, size_t size);
    std::vector<uint8_t> from_base64(const std::string &data);

    uint64_t reverse_bits(uint64_t value, size_t bit_length);

    float get_window(float *window, int window_length, Window window_type);
    float get_window_coe(Window window_type);
    bool get_data_framed_with_window(std::complex<float> *out_data, std::complex<int16_t> *in_data, float *window, int data_length);

    static const double pi = 3.14159265358979;

    template <typename T>
    void fft(T *iq, int iq_length) {
        std::complex<T> *x = (std::complex<T> *)iq;

        int i, j, k, n, nv2, nm1, l, le, le1, ip;
        float ain;
        std::complex<T> t, u, w;
        int nt = iq_length / 2;
        int log2n = (int)std::log2(nt);
        n = 1 << log2n;
        nv2 = n >> 1;
        nm1 = n - 1;
        j = 0;
        for (i = 0; i < nm1; i++) {
            if (i < j) {
                t = x[j];
                x[j] = x[i];
                x[i] = t;
            }
            k = nv2;
            while (k <= j) {
                j -= k;
                k >>= 1;
            }
            j += k;
        }

        for (l = 1; l <= log2n; l++) {
            le = 1 << l;
            le1 = le >> 1;
            ain = (float)(pi / le1);
            u = std::complex<T>(1, 0);
            w = std::complex<T>(cos(ain), -sin(ain));
            for (j = 0; j < le1; j++) {
                for (i = j; i < n; i += le) {
                    ip = i + le1;
                    t = x[ip] * u;
                    x[ip] = x[i] - t;
                    x[i] += t;
                }
                u *= w;
            }
        }
    }

    template <typename T>
    float get_average_level(T *iq, int iq_length) {
        auto complex_iq = static_cast<std::complex<T> *>(static_cast<void *>(iq));
        auto iq_pair_length = iq_length / 2;
        size_t level_count = 0;
        auto level_sum = 0.0f;
        auto temp = 0.0f;
        for (int i = 0; i < iq_pair_length; i++) {
            if (complex_iq[i].real() || complex_iq[i].imag()) {
                temp = std::log10(complex_iq[i].real() * complex_iq[i].real() + complex_iq[i].imag() * complex_iq[i].imag());
                level_sum += temp;
                level_count++;
            }
        }
        return level_count == 0 ? 0.0f : 10 * level_sum / level_count;
    }

    template <typename T>
    float get_maximum_level(T *iq, int iq_length) {
        auto complex_iq = static_cast<std::complex<T> *>(static_cast<void *>(iq));
        auto iq_pair_length = iq_length / 2;
        auto level_max = -99999.0f;
        auto temp = 0.0f;
        for (int i = 0; i < iq_pair_length; i++) {
            if (complex_iq[i].real() || complex_iq[i].imag()) {
                temp = complex_iq[i].real() * complex_iq[i].real() + complex_iq[i].imag() * complex_iq[i].imag();
                level_max = std::max(level_max, temp);
            }
        }
        return level_max <= 0 ? 0.0f : 10 * std::log10(level_max);
    }

    template <typename T>
    float get_minimum_level(T *iq, int iq_length) {
        auto complex_iq = static_cast<std::complex<T> *>(static_cast<void *>(iq));
        auto iq_pair_length = iq_length / 2;
        auto level_min = 99999.0f;
        auto temp = 0.0f;
        for (int i = 0; i < iq_pair_length; i++) {
            if (complex_iq[i].real() || complex_iq[i].imag()) {
                temp = complex_iq[i].real() * complex_iq[i].real() + complex_iq[i].imag() * complex_iq[i].imag();
                level_min = std::min(level_min, temp);
            }
        }
        return level_min <= 0 ? 0.0f : 10 * std::log10(level_min);
    }

    template <typename T>
    T get_average_value(const T *array, int length) {
        if (array == nullptr || length == 0) {
            return static_cast<T>(0);
        }
        double sum = 0.0;
        for (int index = 0; index < length; ++index) {
            sum += array[index];
        }
        return static_cast<T>(sum / length);
    }

    template <typename T>
    T get_variance(const T *array, int length) {
        if (array == nullptr || length == 0) {
            return (T)0;
        }

        T avg = get_average_value(array, length);
        T sum = 0;

        for (int index = 0; index < length; ++index) {
            sum += pow(array[index] - avg, 2);
        }

        return sum / length;
    }

    template <typename T, bool largest>
    std::list<uint32_t> find_n_indices(const std::vector<T> &data, int32_t n) {
        // std::map<T, uint32_t, std::greater<T>> data_map;
        // for (uint32_t index = 0; index < data.size(); ++index) {
        //     data_map[data[index]] = index;
        // }

        // std::list<uint32_t> result;
        // for (auto iter = data_map.begin(); iter != data_map.end() && n > 0; ++iter, --n) {
        //     result.push_back(iter->second);
        // }

        // return result;

        if (n > data.size() || n < 0) {
            n = static_cast<int32_t>(data.size());
        }

        std::vector<uint32_t> indices(data.size());
        std::iota(indices.begin(), indices.end(), 0);

        if (largest) {
            std::partial_sort(indices.begin(), indices.begin() + n, indices.end(), [&](uint32_t i, uint32_t j) {
                return data[i] > data[j];
            });
        } else {
            std::partial_sort(indices.begin(), indices.begin() + n, indices.end(), [&](uint32_t i, uint32_t j) {
                return data[i] < data[j];
            });
        }

        std::list<uint32_t> result_indices(indices.begin(), indices.begin() + n);

        return result_indices;
    }

    template <typename T, bool largest>
    std::list<uint32_t> find_n_peaks(const std::vector<T> &data, int n) {
        if (data.size() < 3) {
            return std::list<uint32_t>(0);
        }

        if (n > data.size() || n < 0) {
            n = data.size();
        }

        std::vector<uint32_t> indices(0);
        if (largest) {
            for (uint32_t index = 1; index < data.size() - 1; ++index) {
                if (data[index] > data[index - 1] && data[index] > data[index + 1]) {
                    indices.push_back(index);
                }
            }
        } else {
            for (uint32_t index = 1; index < data.size() - 1; ++index) {
                if (data[index] < data[index - 1] && data[index] < data[index + 1]) {
                    indices.push_back(index);
                }
            }
        }

        n = std::min(n, static_cast<int>(indices.size()));
        std::list<uint32_t> result_indices(indices.begin(), indices.begin() + n);

        return result_indices;
    }

    template <typename T>
    std::vector<uint32_t> find_n_min_diff_max_sum_indices(const std::vector<T> &a, const std::vector<T> &b, const T delta, int32_t n = -1) {
        std::vector<std::tuple<uint32_t, T, T>> diffs;
        for (uint32_t i = 0; i < a.size(); i++) {
            T abs_diff = std::fabs(a[i] - b[i]);
            T sum = a[i] + b[i];
            diffs.push_back(std::make_tuple(i, abs_diff, sum));
        }

        std::sort(diffs.begin(), diffs.end(), [](const auto &a, const auto &b) {
            if (std::get<1>(a) != std::get<1>(b)) {
                return std::get<1>(a) < std::get<1>(b);
            } else {
                return std::get<2>(a) > std::get<2>(b);
            }
        });

        if (n < 0) {
            n = static_cast<int32_t>(diffs.size());
        }
        std::vector<uint32_t> result;
        for (int32_t i = 0; i < n && i < static_cast<int32_t>(diffs.size()); i++) {
            if (std::get<1>(diffs[i]) <= std::fabs(delta)) {
                result.push_back(std::get<0>(diffs[i]));
            }
        }

        return result;
    }

    template <typename T>
    bool get_data_with_smoothed_window(T *data, uint32_t data_length, T tolerance, int window_length) {
        if (data == nullptr || data_length == 0) {
            return false;
        }
        auto temp_data = std::make_unique<T[]>(data_length + window_length);
        double sum = 0.0;
        // The first window_length / 2 elements are set to the first element of data.
        std::fill_n(temp_data.get(), window_length / 2, data[0]);
        // The next data_length elements are copied from data.
        std::copy(data, data + data_length, temp_data.get() + window_length / 2);
        // The last window_length / 2 elements are set to the last element of data.
        std::fill_n(temp_data.get() + data_length + window_length / 2, window_length / 2, data[data_length - 1]);
        for (uint32_t index = 0; index < data_length; ++index) {
            sum = 0.0;
            for (auto j = index; j < index + window_length; ++j) {
                sum += temp_data[j];
            }
            data[index] = sum / window_length + tolerance;
        }
        return true;
    }

    template <typename T>
    bool get_spectra_noise(T *noise, T *data, uint32_t length, T minimum_level, T tolerance = 6, uint32_t fragment_count = 200, int window_length = 1) {
        if (noise == nullptr || data == nullptr || length == 0 || fragment_count == 0) {
            return false;
        }

        if (fragment_count > length) {
            fragment_count = length;
        }

        auto average_per_fragment = std::make_unique<T[]>(fragment_count);
        auto data_length_per_fragment = length / fragment_count;
        double average_amplitude = 0.0;
        for (uint32_t index = 0; index < length; ++index) {
            average_amplitude += data[index];
        }
        average_amplitude /= length;

        double sum = 0.0;
        if (length % fragment_count > 0) {
            data_length_per_fragment++;
        }

        std::unique_ptr<T[]> temp_data = std::make_unique<T[]>(data_length_per_fragment);
        for (uint32_t i = 0; i < fragment_count; ++i) {
            if (length - (i * data_length_per_fragment) > data_length_per_fragment) {
                std::memset(temp_data.get(), 0, data_length_per_fragment * sizeof(T));
                std::copy(data + i * data_length_per_fragment, data + (i + 1) * data_length_per_fragment, temp_data.get());
                sum = 0.0;
                for (uint32_t j = 0; j < data_length_per_fragment; ++j) {
                    if (temp_data[j] < minimum_level) {
                        temp_data[j] = minimum_level;
                    }
                    sum += temp_data[j];
                }
                average_per_fragment[i] = sum / data_length_per_fragment;
                if (average_per_fragment[i] > average_amplitude) {
                    average_per_fragment[i] = average_amplitude;
                }
                for (uint32_t j = i * data_length_per_fragment; j < (i + 1) * data_length_per_fragment; ++j) {
                    noise[j] = average_per_fragment[i];
                }
            } else {
                std::memset(temp_data.get(), 0, data_length_per_fragment * sizeof(T));
                std::copy(data + i * data_length_per_fragment, data + length, temp_data.get());
                sum = 0.0;
                for (uint32_t j = 0; j < data_length_per_fragment; ++j) {
                    if (temp_data[j] < minimum_level) {
                        temp_data[j] = minimum_level;
                    }
                    sum += temp_data[j];
                }
                average_per_fragment[i] = sum / data_length_per_fragment;
                for (auto j = i * data_length_per_fragment; j < length; ++j) {
                    noise[j] = average_per_fragment[i];
                }
                break;
            }
        }

        return get_data_with_smoothed_window(noise, length, tolerance, window_length);
    }

    template <typename T>
    void get_indexed_signal_list_from_spectra(std::list<std::vector<uint32_t>> &signal_list,
                                              uint64_t start_frequency,
                                              T *spectra,
                                              uint32_t spectra_length,
                                              bool auto_threshold = true,
                                              T preset_threshold = -20,
                                              T reference_level = -20,
                                              T tolerance = 6,
                                              uint64_t rbw = 25000UL,
                                              uint64_t merged_gap_width = 100000UL,
                                              uint64_t min_dropped_width = 2000000UL,
                                              uint64_t max_dropped_width = 25000000UL) {
        std::vector<uint32_t> temp_signal_index_array;

        if (auto_threshold) {
            // auto threshold = get_average_value(spectra, spectra_length) + tolerance;
            auto threshold = std::make_unique<T[]>(spectra_length);
            if (!get_spectra_noise(threshold.get(), spectra, spectra_length, reference_level, tolerance, spectra_length / 4)) {
                return;
            }

            for (uint32_t index = 0; index < spectra_length; ++index) {
                if (spectra[index] > threshold[index]) {
                    temp_signal_index_array.push_back(index);
                } else {
                    if (temp_signal_index_array.size() > 0) {
                        signal_list.push_back(temp_signal_index_array);
                        temp_signal_index_array.clear();
                    }
                }
            }
        } else {
            for (uint32_t index = 0; index < spectra_length; ++index) {
                if (spectra[index] > preset_threshold) {
                    temp_signal_index_array.push_back(index);
                } else {
                    if (temp_signal_index_array.size() > 0) {
                        signal_list.push_back(temp_signal_index_array);
                        temp_signal_index_array.clear();
                    }
                }
            }
        }

        if (temp_signal_index_array.size() > 0) {
            signal_list.push_back(temp_signal_index_array);
        }

        if (signal_list.size() == 0) {
            return;
        }

        std::list<std::vector<uint32_t>>::iterator next_iter = signal_list.begin();
        std::list<std::vector<uint32_t>>::iterator cur_iter = next_iter++;
        while (next_iter != signal_list.end() && cur_iter != signal_list.end()) {
            if (*(next_iter->begin()) - *(cur_iter->end() - 1) < static_cast<int>(1.0 * merged_gap_width / rbw + 0.5)) {
                cur_iter->insert(cur_iter->end(), next_iter->begin(), next_iter->end());
                signal_list.remove(*next_iter++);
            } else {
                cur_iter = next_iter++;
            }
        }

        cur_iter = signal_list.begin();
        while (cur_iter != signal_list.end()) {
            auto bandwidth_count = *(cur_iter->end() - 1) - *(cur_iter->begin());
            if (bandwidth_count < static_cast<int>(1.0 * min_dropped_width / rbw + 0.5) || bandwidth_count > static_cast<int>(1.0 * max_dropped_width / rbw + 0.5)) {
                signal_list.remove(*cur_iter++);
            } else {
                ++cur_iter;
            }
        }

        // if (signal_list.size() > 0) {
        //     std::cout << YELLOW << "signal hit" << std::endl;
        //     cur_iter = signal_list.begin();
        //     while (cur_iter != signal_list.end()) {
        //         auto center_frequency_index = (*(cur_iter->end() - 1) + *(cur_iter->begin())) / 2;
        //         auto center_frequency = start_frequency + center_frequency_index * rbw;
        //         auto bandwidth_count = *(cur_iter->end() - 1) - *(cur_iter->begin());
        //         auto bandwidth = bandwidth_count * rbw;
        //         std::cout << GREEN << "center frequency: " << center_frequency / 1e6 << " MHz, bandwidth: " << bandwidth / 1e3 << " kHz, points: " << bandwidth_count << RESET << std::endl;
        //         ++cur_iter;
        //     }
        // } else {
        //     std::cout << RED << "signal miss" << RESET << std::endl;
        // }
    }

    template <typename T>
    void get_indexed_signal_list_from_paired_spectra(std::list<std::vector<uint32_t>> &signal_list,
                                                     uint64_t start_frequency,
                                                     T *first_spectra,
                                                     T *second_spectra,
                                                     uint32_t spectra_length,
                                                     bool auto_threshold = true,
                                                     T preset_threshold = -20,
                                                     T reference_level = -20,
                                                     T tolerance = 6,
                                                     uint64_t rbw = 25000UL,
                                                     uint64_t merged_gap_width = 100000UL,
                                                     uint64_t min_dropped_width = 2000000UL,
                                                     uint64_t max_dropped_width = 40000000UL) {
        std::vector<uint32_t> temp_signal_index_array;

        if (auto_threshold) {
            // auto first_threshold = get_average_value(first_spectra, spectra_length) + tolerance;
            auto first_threshold = std::make_unique<T[]>(spectra_length);
            if (!get_spectra_noise(first_threshold.get(), first_spectra, spectra_length, reference_level, tolerance, spectra_length / 4)) {
                return;
            }

            auto second_threshold = std::make_unique<T[]>(spectra_length);
            if (!get_spectra_noise(second_threshold.get(), second_spectra, spectra_length, reference_level, tolerance, spectra_length / 4)) {
                return;
            }

            for (uint32_t index = 0; index < spectra_length; ++index) {
                if (first_spectra[index] > first_threshold[index] && second_spectra[index] > second_threshold[index]) {
                    temp_signal_index_array.push_back(index);
                } else {
                    if (temp_signal_index_array.size() > 0) {
                        signal_list.push_back(temp_signal_index_array);
                        temp_signal_index_array.clear();
                    }
                }
            }
        } else {
            for (uint32_t index = 0; index < spectra_length; ++index) {
                if (first_spectra[index] > preset_threshold && second_spectra[index] > preset_threshold) {
                    temp_signal_index_array.push_back(index);
                } else {
                    if (temp_signal_index_array.size() > 0) {
                        signal_list.push_back(temp_signal_index_array);
                        temp_signal_index_array.clear();
                    }
                }
            }
        }

        if (temp_signal_index_array.size() > 0) {
            signal_list.push_back(temp_signal_index_array);
        }

        if (signal_list.size() == 0) {
            return;
        }

        std::list<std::vector<uint32_t>>::iterator next_iter = signal_list.begin();
        std::list<std::vector<uint32_t>>::iterator cur_iter = next_iter++;
        while (next_iter != signal_list.end() && cur_iter != signal_list.end()) {
            if (*(next_iter->begin()) - *(cur_iter->end() - 1) < static_cast<uint32_t>(1.0 * merged_gap_width / rbw + 0.5)) {
                cur_iter->insert(cur_iter->end(), next_iter->begin(), next_iter->end());
                signal_list.remove(*next_iter++);
            } else {
                cur_iter = next_iter++;
            }
        }

        cur_iter = signal_list.begin();
        while (cur_iter != signal_list.end()) {
            auto bandwidth_count = *(cur_iter->end() - 1) - *(cur_iter->begin());
            if (bandwidth_count < static_cast<uint32_t>(1.0 * min_dropped_width / rbw + 0.5) || bandwidth_count > static_cast<uint32_t>(1.0 * max_dropped_width / rbw + 0.5)) {
                signal_list.remove(*cur_iter++);
            } else {
                ++cur_iter;
            }
        }

        // if (signal_list.size() > 0) {
        //     std::cout << YELLOW << "signal hit" << std::endl;
        //     cur_iter = signal_list.begin();
        //     while (cur_iter != signal_list.end()) {
        //         auto center_frequency_index = (*(cur_iter->end() - 1) + *(cur_iter->begin())) / 2;
        //         auto center_frequency = start_frequency + center_frequency_index * rbw;
        //         auto bandwidth_count = *(cur_iter->end() - 1) - *(cur_iter->begin());
        //         auto bandwidth = bandwidth_count * rbw;
        //         std::cout << GREEN << "center frequency: " << center_frequency / 1e6 << " MHz, bandwidth: " << bandwidth / 1e3 << " kHz, points: " << bandwidth_count << RESET << std::endl;
        //         ++cur_iter;
        //     }
        // } else {
        //     std::cout << RED << "signal miss" << RESET << std::endl;
        // }
    }

    template <typename T>
    std::vector<T> resample(const T *input_data, uint32_t length, int in_rate, int out_rate) {
        // 计算重采样率
        double resample_rate = (double)out_rate / in_rate;
        // 计算输出信号的长度
        uint32_t output_length = (uint32_t)(length * resample_rate);
        // 初始化输出信号
        std::vector<T> output_signal(output_length, 0);

        // 遍历输入信号
        for (uint32_t i = 0; i < length; i++) {
            // 计算当前输入信号对应的输出信号的索引
            uint32_t output_index = (uint32_t)(i * resample_rate);
            // 如果当前输出信号的索引超出范围，则跳过
            if (output_index >= output_length) {
                continue;
            }
            // 将当前输入信号的值加到对应的输出信号上
            output_signal[output_index] += input_data[i];
        }

        // 返回输出信号
        return output_signal;
    }

    bool get_low_pass_iir_coefficients(double *numerator_coeffs, double *denominator_coeffs, uint32_t coeff_length, uint64_t cutoff_frequency, uint64_t sampling_rate);

    bool get_low_pass_fir_coefficients(double *coeffs, uint32_t coeff_length, uint64_t cutoff_frequency, uint64_t sampling_rate);
}

#endif