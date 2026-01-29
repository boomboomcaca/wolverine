#if defined(__linux__) && defined(__GNUC__)
#if defined(__x86_64__)
__asm__(".symver log2, log2@GLIBC_2.2.5");
#elif defined(__i386__)
__asm__(".symver log2, log2@GLIBC_2.1");
#elif defined(__arm__)
__asm__(".symver log2, log2@GLIBC_2.4");
#endif
#endif

#include "utils.h"
#include "uuid.h"
#include <cmath>
#include <complex>
#include <string>

namespace misc {
    std::string generate_uuid() {
        std::random_device rd;
        auto seed_data = std::array<int, std::mt19937::state_size>{};
        std::generate(std::begin(seed_data), std::end(seed_data), std::ref(rd));
        std::seed_seq seq(std::begin(seed_data), std::end(seed_data));
        std::mt19937 generator(seq);
        uuids::uuid_random_generator gen{generator};
        uuids::uuid uuid = gen();

        return uuids::to_string(uuid);
    }

    bool is_valid_uuid(const std::string &value) {
        if (value.empty()) {
            return false;
        }
        auto uuid = uuids::uuid::from_string(value);
        return uuid.has_value();
    }

    bool is_empty_uuid(const std::string &value) {
        if (value.empty()) {
            return false;
        }

        auto uuid = uuids::uuid::from_string(value);
        if (uuid.has_value() && uuid.value().is_nil()) {
            return true;
        }

        return false;
    }

    void trim_left_whitespace(std::string &value) {
        value.erase(0, value.find_first_not_of(" \t\n\r"));
    }

    void trim_right_whitespace(std::string &value) {
        value.erase(value.find_last_not_of(" \t\n\r") + 1);
    }

    void trim_whitespace(std::string &value) {
        trim_left_whitespace(value);
        trim_right_whitespace(value);
    }

    void split(std::vector<std::string> &result, const std::string &value, const std::string &delimiter, bool append_empty) {
        size_t pos = 0;
        std::string temp_value = value;
        std::string token;
        while ((pos = temp_value.find(delimiter)) != std::string::npos) {
            token = temp_value.substr(0, pos);
            trim_whitespace(token);
            if (append_empty || !token.empty()) {
                result.push_back(token);
            }
            temp_value.erase(0, pos + delimiter.length());
        }
        if (append_empty || !temp_value.empty()) {
            result.push_back(temp_value);
        }
    }

    static const std::string base64_chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                            "abcdefghijklmnopqrstuvwxyz"
                                            "0123456789+/";

    static inline bool is_base64(uint8_t c) {
        return (::isalnum(c) || (c == '+') || (c == '/'));
    }

    std::string to_base64(uint8_t *data, size_t size) {
        std::string ret;
        int i = 0;
        int j = 0;
        uint8_t char_array_3[3];
        uint8_t char_array_4[4];

        while (size--) {
            char_array_3[i++] = *(data + j);
            j++;
            if (i == 3) {
                char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
                char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
                char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
                char_array_4[3] = char_array_3[2] & 0x3f;

                for (i = 0; (i < 4); i++) {
                    ret += base64_chars[char_array_4[i]];
                }
                i = 0;
            }
        }

        if (i) {
            for (j = i; j < 3; j++) {
                char_array_3[j] = '\0';
            }

            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;

            for (j = 0; (j < i + 1); j++) {
                ret += base64_chars[char_array_4[j]];
            }

            while ((i++ < 3)) {
                ret += '=';
            }
        }

        return ret;
    }

    std::vector<uint8_t> from_base64(const std::string &data) {
        auto in_len = data.size();
        auto i = 0;
        auto j = 0;
        auto in_ = 0;
        uint8_t char_array_4[4], char_array_3[3];
        std::vector<uint8_t> ret;

        while (in_len-- && (data[in_] != '=') && is_base64(data[in_])) {
            char_array_4[i++] = data[in_];
            in_++;
            if (i == 4) {
                for (i = 0; i < 4; i++) {
                    char_array_4[i] = base64_chars.find(char_array_4[i]);
                }

                char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
                char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
                char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

                for (i = 0; (i < 3); i++) {
                    ret.push_back(char_array_3[i]);
                }
                i = 0;
            }
        }

        if (i) {
            for (j = i; j < 4; j++) {
                char_array_4[j] = 0;
            }

            for (j = 0; j < 4; j++) {
                char_array_4[j] = base64_chars.find(char_array_4[j]);
            }

            char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
            char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
            char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

            for (j = 0; (j < i - 1); j++) {
                ret.push_back(char_array_3[j]);
            }
        }

        return ret;
    }

    uint64_t reverse_bits(uint64_t value, size_t bit_length) {
        // uint64_t result = 0;
        // for (size_t i = 0; i < bit_length; i++) {
        //     result <<= 1;
        //     result |= (value & 1);
        //     value >>= 1;
        // }
        // return result;

        value = ((value & 0xffffffff00000000) >> 32) | ((value & 0x00000000ffffffff) << 32);
        value = ((value & 0xffff0000ffff0000) >> 16) | ((value & 0x0000ffff0000ffff) << 16);
        value = ((value & 0xff00ff00ff00ff00) >> 8) | ((value & 0x00ff00ff00ff00ff) << 8);
        value = ((value & 0xf0f0f0f0f0f0f0f0) >> 4) | ((value & 0x0f0f0f0f0f0f0f0f) << 4);
        value = ((value & 0xcccccccccccccccc) >> 2) | ((value & 0x3333333333333333) << 2);
        value = ((value & 0xaaaaaaaaaaaaaaaa) >> 1) | ((value & 0x5555555555555555) << 1);
        return value >> (64 - bit_length);
    }

    float get_window(float *window, int window_length, Window window_type) {
        float coe = 0;
        switch (window_type) {
        case Window::Rectangle:
            for (int i = 0; i < window_length; i++) {
                window[i] = 1;
            }
            coe = -1.0f;
            break;
        case Window::Hamming:
            for (int i = 0; i < window_length; i++) {
                window[i] = static_cast<float>(0.54 - 0.46 * cos(2 * pi * i / (window_length - 1)));
            }
            coe = 1.852f;
            break;
        case Window::Hanning:
            for (int i = 0; i < window_length; i++) {
                window[i] = static_cast<float>(0.5 * (1 - cos(2 * pi * i / (window_length - 1))));
            }
            coe = 1.63f;
            break;
        case Window::Blackman:
            for (int i = 0; i < window_length; i++) {
                window[i] = static_cast<float>(0.42 - 0.5 * cos(2 * pi * i / (window_length - 1)) + 0.08 * cos(4 * pi * i / (window_length - 1)));
            }
            coe = 1.76f;
            break;
        default:
            break;
        }
        return coe;
    }

    float get_window_coe(Window window_type) {
        float coe = 0;
        switch (window_type) {
        case Window::Rectangle:
            coe = -1.0f;
            break;
        case Window::Hamming:
            coe = 1.852f;
            break;
        case Window::Hanning:
            coe = 1.63f;
            break;
        case Window::Blackman:
            coe = 1.76f;
            break;
        default:
            break;
        }
        return coe;
    }

    bool get_data_framed_with_window(std::complex<float> *out_data, std::complex<int16_t> *in_data, float *window, int data_length) {
        if (out_data == nullptr || in_data == nullptr || window == nullptr) {
            return false;
        }
        for (auto index = 0; index < data_length; index++) {
            out_data[index] = in_data[index];
            out_data[index] *= window[index];
        }
        return true;
    }

    bool get_low_pass_iir_coefficients(double *numerator_coeffs, double *denominator_coeffs, uint32_t coeff_length, uint64_t cutoff_frequency, uint64_t sampling_rate) {
        if (numerator_coeffs == nullptr || denominator_coeffs == nullptr || coeff_length != 51 || cutoff_frequency >= sampling_rate) {
            return false;
        }

        static uint64_t last_cutoff_frequency = 0;
        static uint64_t last_sampling_rate = 0;
        static double temp_numerator_coeffs[51];
        static double temp_denominator_coeffs[51];
        if (last_cutoff_frequency != cutoff_frequency || last_sampling_rate != sampling_rate) {
            double wn = 2.0 * cutoff_frequency / sampling_rate;
            for (auto index = 0; index <= 50; ++index) {
                if (index == 0) {
                    temp_numerator_coeffs[index] = 1.0;
                    temp_denominator_coeffs[index] = 0.0;
                } else if (index == 50) {
                    temp_numerator_coeffs[index] = 0.0;
                    temp_denominator_coeffs[index] = 0.0;
                } else {
                    double sin_wn = sin(wn);
                    double cos_wn = cos(wn);
                    double alpha = sin_wn / (2 * cos_wn);
                    temp_numerator_coeffs[index] = 2 * alpha * cos_wn;
                    temp_denominator_coeffs[index] = -2 * alpha * cos_wn;
                }
            }
            last_cutoff_frequency = cutoff_frequency;
            last_sampling_rate = sampling_rate;
        }

        std::memcpy(numerator_coeffs, temp_numerator_coeffs, 51 * sizeof(double));
        std::memcpy(denominator_coeffs, temp_denominator_coeffs, 51 * sizeof(double));

        return true;
    }

    bool get_low_pass_fir_coefficients(double *coeffs, uint32_t coeff_length, uint64_t cutoff_frequency, uint64_t sampling_rate) {
        if (coeffs == nullptr || coeff_length != 51 || cutoff_frequency >= sampling_rate) {
            return false;
        }

        static uint64_t last_cutoff_frequency = 0;
        static uint64_t last_sampling_rate = 0;
        static double temp_coeffs[51];
        if (last_cutoff_frequency != cutoff_frequency || last_sampling_rate != sampling_rate) {
            double wn = 2.0 * pi * cutoff_frequency / (sampling_rate / 2.0);
            for (auto index = 0; index < 51; ++index) {
                if (index == 25) {
                    temp_coeffs[index] = wn / pi * (0.5 - 0.5 * cos(2 * pi * index / 50));
                } else {
                    temp_coeffs[index] = sin(wn * (index - 25)) / (pi * (index - 25)) * (0.5 - 0.5 * cos(2 * pi * index / 50));
                }
            }
            std::reverse(temp_coeffs, temp_coeffs + 51);
            last_cutoff_frequency = cutoff_frequency;
            last_sampling_rate = sampling_rate;
        }

        std::memcpy(coeffs, temp_coeffs, 51 * sizeof(double));

        return true;
    }
}