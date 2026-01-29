#include "sse_extension.h"
#include "common_macro.h"
#include <cstring>
#include <fstream>
#include <iostream>

namespace bll {
    SSExtension::SSExtension(uint64_t minimum_frequency, uint64_t maximum_frequency, uint32_t input_channel_count)
        : __sse_frequency_calibration_hit_set(),
          __sse_calibration_buffer(nullptr),
          __sse_calibration_buffer_size(0),
          __minimum_frequency(minimum_frequency),
          __maximum_frequency(maximum_frequency),
          __input_channel_count(input_channel_count) {
        if (input_channel_count < 3 || (maximum_frequency < minimum_frequency)) {
            return;
        }

        auto theory_cpc_size = (static_cast<int32_t>((maximum_frequency - minimum_frequency) / 1e6) + 1) * input_channel_count * sizeof(float);
        std::ifstream file_("sse.cpc", std::ios::binary);
        try {

            if (file_.is_open()) {
                file_.seekg(0, std::ios::end);
                auto file_size = file_.tellg();
                file_.seekg(0, std::ios::beg);
                if (file_size > 2 * sizeof(uint64_t)) {
                    file_.read(reinterpret_cast<char *>(&__minimum_frequency), sizeof(uint64_t));
                    file_.read(reinterpret_cast<char *>(&__maximum_frequency), sizeof(uint64_t));
                    auto sse_calibration_buffer_size = file_size - static_cast<std::streampos>(2 * sizeof(uint64_t));
                    if (theory_cpc_size >= sse_calibration_buffer_size) {
                        __sse_calibration_buffer = new uint8_t[sse_calibration_buffer_size];
                        __sse_calibration_buffer_size = sse_calibration_buffer_size;
                        file_.read(reinterpret_cast<char *>(__sse_calibration_buffer), sse_calibration_buffer_size);
                    }
                }
                file_.close();
            } else {
                __sse_calibration_buffer_size = theory_cpc_size;
                __sse_calibration_buffer = new uint8_t[__sse_calibration_buffer_size];
                std::memset(__sse_calibration_buffer, 0, __sse_calibration_buffer_size);
            }
        } catch (const std::exception &ex) {
            std::cerr << RED << "Error occurs in file: " << __FILE__ << ", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            if (file_.is_open()) {
                file_.close();
            }
        }
    }

    SSExtension::~SSExtension() {
        if (__sse_calibration_buffer) {
            delete[] __sse_calibration_buffer;
            __sse_calibration_buffer = nullptr;
        }
        __sse_frequency_calibration_hit_set.clear();
    }

    SSExtension::SSExtension(const SSExtension &extension) {
        if (this == &extension) {
            return;
        }
        delete[] __sse_calibration_buffer;
        __sse_calibration_buffer_size = extension.__sse_calibration_buffer_size;
        __sse_calibration_buffer = new uint8_t[__sse_calibration_buffer_size];
        std::memcpy(__sse_calibration_buffer, extension.__sse_calibration_buffer, __sse_calibration_buffer_size);

        __sse_frequency_calibration_hit_set = extension.__sse_frequency_calibration_hit_set;

        __minimum_frequency = extension.__minimum_frequency;
        __maximum_frequency = extension.__maximum_frequency;
    }

    SSExtension::SSExtension(SSExtension &&extension) {
        if (this == &extension) {
            return;
        }
        __sse_calibration_buffer = extension.__sse_calibration_buffer;
        __sse_calibration_buffer_size = extension.__sse_calibration_buffer_size;
        __sse_frequency_calibration_hit_set = std::move(extension.__sse_frequency_calibration_hit_set);
        __minimum_frequency = extension.__minimum_frequency;
        __maximum_frequency = extension.__maximum_frequency;

        extension.__sse_calibration_buffer = nullptr;
        extension.__sse_calibration_buffer_size = 0;
    }

    SSExtension &SSExtension::operator=(const SSExtension &extension) {
        if (this != &extension) {
            delete[] __sse_calibration_buffer;
            __sse_calibration_buffer_size = extension.__sse_calibration_buffer_size;
            __sse_calibration_buffer = new uint8_t[__sse_calibration_buffer_size];
            std::memcpy(__sse_calibration_buffer, extension.__sse_calibration_buffer, __sse_calibration_buffer_size);

            __sse_frequency_calibration_hit_set = extension.__sse_frequency_calibration_hit_set;

            __minimum_frequency = extension.__minimum_frequency;
            __maximum_frequency = extension.__maximum_frequency;
        }

        return *this;
    }

    SSExtension &SSExtension::operator=(SSExtension &&extension) {
        if (this != &extension) {
            __sse_calibration_buffer = extension.__sse_calibration_buffer;
            __sse_calibration_buffer_size = extension.__sse_calibration_buffer_size;
            __sse_frequency_calibration_hit_set = std::move(extension.__sse_frequency_calibration_hit_set);
            __minimum_frequency = extension.__minimum_frequency;
            __maximum_frequency = extension.__maximum_frequency;

            extension.__sse_calibration_buffer = nullptr;
            extension.__sse_calibration_buffer_size = 0;
        }
        return *this;
    }

    bool SSExtension::read_sse_calibration(uint64_t frequency, float *calibration, uint32_t calibration_length, uint32_t &read_calibration_length) {
        read_calibration_length = 0;
        if (!calibration || calibration_length <= 0) {
            return false;
        }

        if (calibration_length > __input_channel_count) {
            read_calibration_length = __input_channel_count;
        } else {
            read_calibration_length = calibration_length;
        }

        if (frequency < __minimum_frequency) {
            frequency = __minimum_frequency;
        } else if (frequency > __maximum_frequency) {
            frequency = __maximum_frequency;
        }
        if (!__sse_frequency_calibration_hit_set.count(static_cast<uint64_t>(frequency / 1e6))) {
            return false;
        }

        auto index = static_cast<uint32_t>((frequency - __minimum_frequency) / 1e6) * __input_channel_count * sizeof(float);
        std::memcpy(calibration, __sse_calibration_buffer + index, read_calibration_length * sizeof(float));

        return true;
    }

    bool SSExtension::write_sse_calibration(uint64_t frequency, const float *calibration, uint32_t calibration_legnth, uint32_t &written_calibration_length) {
        written_calibration_length = 0;
        if (!calibration || calibration_legnth <= 0) {
            return false;
        }

        if (frequency < __minimum_frequency || frequency > __maximum_frequency) {
            return false;
        }

        if (calibration_legnth > __input_channel_count) {
            written_calibration_length = __input_channel_count;
        } else {
            written_calibration_length = calibration_legnth;
        }

        auto index = static_cast<uint32_t>((frequency - __minimum_frequency) / 1e6) * __input_channel_count * sizeof(float);
        std::memcpy(__sse_calibration_buffer + index, calibration, written_calibration_length * sizeof(float));
        __sse_frequency_calibration_hit_set.insert(static_cast<uint64_t>(frequency / 1e6));

        return true;
    }

    bool SSExtension::flush_sse_calibration() {
        if (!__sse_calibration_buffer || __sse_calibration_buffer_size <= 0) {
            return false;
        }

        std::ofstream file_("sse.cpc", std::ios::binary);
        try {
            if (file_.is_open()) {
                file_.write(reinterpret_cast<char *>(__minimum_frequency), sizeof(__minimum_frequency));
                file_.write(reinterpret_cast<char *>(__maximum_frequency), sizeof(__maximum_frequency));
                file_.write(reinterpret_cast<char *>(__sse_calibration_buffer), __sse_calibration_buffer_size);
                file_.close();
                return true;
            } else {
                return false;
            }
        } catch (const std::exception &ex) {
            std::cerr << RED << "Error occurs in file: " << __FILE__ << ", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            if (file_.is_open()) {
                file_.close();
            }
            return false;
        }
    }
}