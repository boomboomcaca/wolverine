#include "tsrl608a1_sdr.h"
#include "bll/proto_enum.h"
#include <thread>

using namespace misc;
using namespace bll;

namespace core {
    static const RadioControlInformation radio_control_info{
        20000000,
        8000000000,
        10000,
        0,
        50,
        1,
        1,
        500000,
        40000000,
        26,
        {
            {40000000, 51200000, 0, 524288},
            {20000000, 25600000, 0, 524288},
            {10000000, 12800000, 0, 524288},
            {5000000, 6400000, 0, 524288},
            {2500000, 3200000, 0, 524288},
            {2000000, 2560000, 0, 524288},
            {1250000, 1600000, 0, 524288},
            {1000000, 1280000, 0, 524288},
            {800000, 1024000, 0, 524288},
            {500000, 640000, 0, 524288},
            {300000, 384000, 0, 524288},
            {250000, 320000, 0, 524288},
            {200000, 256000, 0, 524288},
            {150000, 192000, 0, 262144},
            {120000, 153600, 0, 262144},
            {100000, 128000, 0, 262144},
            {50000, 64000, 0, 65536},
            {30000, 38400, 0, 32768},
            {20000, 25600, 0, 32768},
            {15000, 19200, 0, 32768},
            {10000, 12800, 0, 16384},
            {5000, 6400, 0, 8192},
            {4000, 5120, 0, 8192},
            {3200, 4096, 0, 8192},
            {2500, 3200, 0, 8192},
            {1000, 1280, 0, 8192},
        }};

    static uint64_t convert_to_rf_code(uint8_t prefix, uint8_t command, uint64_t data, uint32_t data_bit_width, uint32_t all_bit_width) {
        uint64_t code = prefix;
        uint8_t check_sum = 0x0;

        auto data_loop_count = data_bit_width / 5;
        auto pre_data_bit_width = data_bit_width % 5;

        check_sum ^= (((1 << pre_data_bit_width) - 1) & data);
        auto invalid_data = data >> pre_data_bit_width;

        for (uint32_t index = 0; index < data_loop_count; ++index) {
            check_sum ^= (invalid_data >> (index * 5));
        }
        check_sum ^= command;

        code = (code << 5) | (check_sum & 0x1f);
        code = (code << data_bit_width) | (data & ((1 << data_bit_width) - 1));
        code = (code << 5) | (command & 0x1f);

        code = reverse_bits(code, all_bit_width);

        return code;
    }

    static uint64_t convert_to_simple_rf_code(uint8_t command, uint64_t data, uint32_t data_bit_width, uint32_t all_bit_width) {
        uint64_t code = data;
        code = (code << data_bit_width) | (data & ((1 << data_bit_width) - 1));
        code = (code << 5) | (command & 0x1f);

        code = reverse_bits(code, all_bit_width);

        return code;
    }

    TSRL608A1SDR::TSRL608A1SDR(std::unique_ptr<SDRStrategy> sdr_strategy, uint32_t device_index, uint32_t ddc_channel_index)
        : SDR(std::move(sdr_strategy), device_index, ddc_channel_index, radio_control_info, nullptr, 0) {
    }

    TSRL608A1SDR::~TSRL608A1SDR() {}

    uint32_t TSRL608A1SDR::get_rf_input_count() const { return 1; }

    bool TSRL608A1SDR::share_rf_local_oscillator() const { return true; }

    bool TSRL608A1SDR::set_rf_frequency(uint64_t frequency) {
        uint8_t prefix = 0x15;
        uint8_t command = 0x0;
        uint64_t data = static_cast<uint64_t>(frequency / 1000000.0 * 100);
        uint32_t data_bit_width = 21;
        uint32_t all_bit_width = 36;
        auto code = convert_to_rf_code(prefix, command, data, data_bit_width, all_bit_width);

        return set_rf_code_from_api(code, all_bit_width);
    }

    bool TSRL608A1SDR::set_rf_frequencies(const uint64_t *frequencies, const int32_t *antenna_codes, uint32_t count) {
        if (frequencies == nullptr || count == 0) {
            return false;
        }

        uint8_t prefix = 0x15;
        uint8_t command = 0x0;
        uint32_t data_bit_width = 21;
        uint32_t all_bit_width = 36;
        std::unique_ptr<uint8_t[]> sampling_upside_down(new uint8_t[count]);
        std::unique_ptr<uint64_t[]> codes(new uint64_t[count]);
        for (uint32_t index = 0; index < count; ++index) {
            sampling_upside_down[index] = get_data_upside_down_by_frequency(frequencies[index]) ? 1 : 0;
            uint64_t data = static_cast<uint64_t>(frequencies[index] / 1000000.0 * 100);
            codes[index] = convert_to_rf_code(prefix, command, data, data_bit_width, all_bit_width);
        }

        return set_rf_codes_from_api(codes.get(), antenna_codes, sampling_upside_down.get(), count, all_bit_width);
    }

    bool TSRL608A1SDR::set_rf_if_attenuation(int32_t attenuation) {
        RadioFrequencyMode mode = RadioFrequencyMode::Normal;
        get_radio_frequency_mode(mode);

        attenuation = attenuation < radio_control_info.minimum_attenuation ? radio_control_info.minimum_attenuation : (attenuation > radio_control_info.maximum_attenuation ? radio_control_info.maximum_attenuation : attenuation);
        int32_t rf_attenuation = 0;
        int32_t if_attenuation = 0;
        int32_t maximum_rf_attenuation = mode == RadioFrequencyMode::LowDistort ? 10 : 30;

        if (attenuation > maximum_rf_attenuation) {
            rf_attenuation = maximum_rf_attenuation;
        } else {
            rf_attenuation = attenuation;
            rf_attenuation = rf_attenuation / radio_control_info.rf_attenuation_resolution * radio_control_info.rf_attenuation_resolution;
        }
        if_attenuation = attenuation - rf_attenuation;
        if_attenuation = if_attenuation / radio_control_info.if_attenuation_resolution * radio_control_info.if_attenuation_resolution;

        uint8_t prefix = 0x15;
        uint8_t command = 0x1;
        uint64_t rf_data = rf_attenuation;
        uint32_t data_bit_width = 6;
        uint32_t all_bit_width = 21;
        auto rf_code = convert_to_rf_code(prefix, command, rf_data, data_bit_width, all_bit_width);

        command = 0x2;
        uint64_t if_data = if_attenuation;
        auto if_code = convert_to_rf_code(prefix, command, if_data, data_bit_width, all_bit_width);

        if (!set_rf_code_from_api(rf_code, all_bit_width)) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        if (!set_rf_code_from_api(if_code, all_bit_width)) {
            return false;
        }

        return true;
    }

    bool TSRL608A1SDR::set_rf_mode(RadioFrequencyMode value) {
        uint8_t prefix = 0x15;
        uint8_t command = 0x3;
        uint64_t data = value == RadioFrequencyMode::Normal ? 0x0 : (value == RadioFrequencyMode::LowNoise ? 0x1 : 0x2);
        uint32_t data_bit_width = 3;
        uint32_t all_bit_width = 18;
        auto code = convert_to_rf_code(prefix, command, data, data_bit_width, all_bit_width);

        return set_rf_code_from_api(code, all_bit_width);
    }

    bool TSRL608A1SDR::set_rf_bandwidth(uint64_t value) {
        auto minimum_bandwidth_index = radio_control_info.bandwidth_count - 1 < 0 ? 0 : radio_control_info.bandwidth_count - 1;
        value = value < radio_control_info.bandwidth_control_info[minimum_bandwidth_index].bandwidth ? radio_control_info.bandwidth_control_info[minimum_bandwidth_index].bandwidth
                                                                                                     : (value > radio_control_info.bandwidth_control_info[0].bandwidth ? radio_control_info.bandwidth_control_info[0].bandwidth
                                                                                                                                                                       : value);
        uint8_t prefix = 0x15;
        uint8_t command = 0x4;
        uint64_t data = value <= 500000 ? 0x1 : 0x3;
        uint32_t data_bit_width = 3;
        uint32_t all_bit_width = 18;
        auto code = convert_to_rf_code(prefix, command, data, data_bit_width, all_bit_width);

        return set_rf_code_from_api(code, all_bit_width);
    }

    bool TSRL608A1SDR::set_rf(uint64_t frequency, int32_t attenuation, RadioFrequencyMode mode, uint64_t bandwidth) {
        attenuation = attenuation < radio_control_info.minimum_attenuation ? radio_control_info.minimum_attenuation : (attenuation > radio_control_info.maximum_attenuation ? radio_control_info.maximum_attenuation : attenuation);
        int32_t rf_attenuation = 0;
        int32_t if_attenuation = 0;
        int32_t maximum_rf_attenuation = mode == RadioFrequencyMode::LowDistort ? 10 : 30;

        if (attenuation > maximum_rf_attenuation) {
            rf_attenuation = maximum_rf_attenuation;
        } else {
            rf_attenuation = attenuation;
            rf_attenuation = rf_attenuation / radio_control_info.rf_attenuation_resolution * radio_control_info.rf_attenuation_resolution;
        }
        if_attenuation = attenuation - rf_attenuation;
        if_attenuation = if_attenuation / radio_control_info.if_attenuation_resolution * radio_control_info.if_attenuation_resolution;

        uint8_t prefix = 0x15;
        uint8_t command = 0x1f;
        uint64_t data = (static_cast<uint64_t>(frequency / 1000000.0 * 100) & ((1 << 21) - 1));
        data = (data << 6) | (static_cast<uint64_t>(rf_attenuation) & ((1 << 6) - 1));
        data = (data << 6) | (static_cast<uint64_t>(if_attenuation) & ((1 << 6) - 1));
        data = (data << 3) | (static_cast<uint64_t>(mode) & ((1 << 3) - 1));
        data = (data << 3) | (static_cast<uint64_t>(bandwidth) & ((1 << 3) - 1));
        data = (data << 3) | (static_cast<uint64_t>(0) & ((1 << 3) - 1));
        data = (data << 2) | (static_cast<uint64_t>(0) & ((1 << 2) - 1));
        uint32_t data_bit_width = 44;
        uint32_t all_bit_width = 59;
        auto code = convert_to_rf_code(prefix, command, data, data_bit_width, all_bit_width);

        return set_rf_code_from_api(code, all_bit_width);
    }

    bool TSRL608A1SDR::get_rf(uint64_t &frequency, int32_t &attenuation, RadioFrequencyMode &mode, uint64_t &bandwidth) {
        uint8_t prefix = 0x15;
        uint8_t command = 0x7;
        uint8_t check_sum = 0x7;
        uint64_t code = prefix << 5 | (check_sum & 0x1f);
        code = code << 5 | (command & 0x1f);
        uint32_t all_bit_width = 15;

        code = reverse_bits(code, all_bit_width);
        uint64_t value = 0;
        auto result = get_rf_result_code_from_api(code, all_bit_width, value);

        value = reverse_bits(value, 44);
        bandwidth = (value >> 5) & ((1 << 3) - 1);
        auto temp_mode = (value >> 3) & ((1 << 3) - 1);
        mode = temp_mode == 0 ? RadioFrequencyMode::Normal : (temp_mode == 1 ? RadioFrequencyMode::LowNoise : RadioFrequencyMode::LowDistort);
        auto if_attenuation = (value >> 3) & ((1 << 6) - 1);
        auto rf_attenuation = (value >> 6) & ((1 << 6) - 1);
        attenuation = static_cast<int32_t>(if_attenuation + rf_attenuation);
        frequency = (value >> 6) & ((1 << 21) - 1);
        frequency = static_cast<uint64_t>(frequency / 100.0 * 1000000);

        return result;
    }

    bool TSRL608A1SDR::get_rf_temperature(float &value) {
        return false;
    }

    bool TSRL608A1SDR::set_if_ddc(int64_t frequency, uint64_t bandwidth) {
        auto data_upside_down = get_data_upside_down();
        uint64_t ddc = 0;
        if (__ddc_channel_index == 0) {
            ddc = bandwidth <= 500000 ? 70000000 : 76800000;
            set_intermediate_frequency(ddc);

            float frequency_offset_ratio = 0;
            get_frequency_offset_ratio(frequency_offset_ratio);
            auto offset = frequency_offset_ratio * frequency;
            ddc -= (data_upside_down ? -1 : 1) * static_cast<int64_t>(offset);
            frequency = static_cast<int64_t>(fmod(frequency, 10000));
            ddc += (data_upside_down ? -1 : 1) * frequency;
        } else {
            // ddc = 76800000;
            if (!get_intermediate_frequency(ddc)) {
                return false;
            }
            ddc += (data_upside_down ? -1 : 1) * frequency;
        }

        if (!set_if_frequency_from_api(ddc)) {
            return false;
        }
        if (!set_if_bandwidth_from_api(bandwidth)) {
            return false;
        }

        return true;
    }

    bool TSRL608A1SDR::set_if_bandwidth(uint64_t value) {
        return set_if_bandwidth_from_api(value);
    }
}