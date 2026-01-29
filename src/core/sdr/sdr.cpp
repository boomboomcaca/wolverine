#include "sdr.h"
#include "cfg/configurator.h"
#include "misc/mutex_lock.h"
#include <cmath>

using namespace cfg;
using namespace misc;

namespace core {

#if defined(Z501BX) || defined(Z502AX)

    DWORD data_callback_master(char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        return SDR::data_callback_generic(0, buffer, buffer_size, remaining_size);
    }

    DWORD data_callback_slave1(char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        return SDR::data_callback_generic(1, buffer, buffer_size, remaining_size);
    }

    DWORD data_callback_slave2(char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        return SDR::data_callback_generic(2, buffer, buffer_size, remaining_size);
    }

    DWORD data_callback_slave3(char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        return SDR::data_callback_generic(3, buffer, buffer_size, remaining_size);
    }

    DWORD data_callback_slave4(char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        return SDR::data_callback_generic(4, buffer, buffer_size, remaining_size);
    }

    DWORD data_callback_slave5(char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        return SDR::data_callback_generic(5, buffer, buffer_size, remaining_size);
    }

    DWORD data_callback_slave6(char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        return SDR::data_callback_generic(6, buffer, buffer_size, remaining_size);
    }

    DWORD data_callback_slave7(char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        return SDR::data_callback_generic(7, buffer, buffer_size, remaining_size);
    }

    DWORD data_callback_slave8(char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        return SDR::data_callback_generic(8, buffer, buffer_size, remaining_size);
    }

    SDR *SDR::__instances[MAX_DDC_COUNT + 1] = {
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
    };

    pfnDataRecv SDR::__data_callback_handlers[MAX_DDC_COUNT + 1] = {
        data_callback_master,
        data_callback_slave1,
        data_callback_slave2,
        data_callback_slave3,
        data_callback_slave4,
        data_callback_slave5,
        data_callback_slave6,
        data_callback_slave7,
        data_callback_slave8,
    };

    DWORD SDR::data_callback_generic(uint32_t instance_index, char *buffer, unsigned long buffer_size, unsigned long remaining_size) {
        if (SDR::__instances[instance_index] == nullptr) {
            return 0;
        }
        return SDR::__instances[instance_index]->on_data_captured(instance_index, buffer, static_cast<int>(buffer_size), false);
    }

#endif

    bool SDR::__device_initialized = false;
    uint64_t SDR::__intermediate_frequency = 0;
    uint64_t SDR::__radio_frequency = 0;

    SDR::SDR(std::unique_ptr<SDRStrategy> strategy,
             uint32_t device_index,
             uint32_t ddc_channel_index,
             const RadioControlInformation &radio_control_info,
             const uint64_t (*frequency_band_for_data_upside_down)[2],
             uint32_t frequency_band_count_for_data_upside_down)
        : __sampling_event(true, false),
          __buffer_size(MAX_SDR_SAMPLING_SIZE),
          __read_buffer_size(0),
          __buffer(new uint8_t[MAX_SDR_SAMPLING_SIZE]), // 256kB
          __device_index(device_index),
          __ddc_channel_index(ddc_channel_index),
          __radio_control_info(radio_control_info),
          __frequency_bands_for_data_upside_down(frequency_band_for_data_upside_down),
          __frequency_band_count_for_data_upside_down(frequency_band_count_for_data_upside_down),
          __frequency(0),
          __bandwidth(0),
          __bandwidth_index(14),
          __radio_frequency_mode(RadioFrequencyMode::LowNoise),
          __attenuation(-1),
          __frequencies(nullptr),
          __frequency_count(0),
          __sampling_mode(SamplingMode::Single),
          __sampling_data_type(SamplingDataType::IQ),
          __sampling_trigger_mode(SamplingTriggerMode::Monitoring),
          __window(Window::Blackman),
          __detection(InnerDetection::Peak),
          __sampling_restarting_time(std::chrono::high_resolution_clock::now()),
          __channel_count(Configurator::get_instance().get_channel_count()),
          __stablization_period(Configurator::get_instance().get_stablization_period()),
          __invalid_data_ratio(Configurator::get_instance().get_invalid_data_percentage() / 100.0f),
          __frequency_offset_ratio(Configurator::get_instance().get_frequency_offset_ratio()),
          __sdr_strategy(std::move(strategy)),
          __parameter_mutex(),
          __running_in_continuous_mode_flag(false),
          __circular_buffer_queue() {

        std::memset(__buffer.get(), 0, sizeof(uint8_t) * __buffer_size);
#if defined(Z501BX) || defined(Z502AX)
        if (ddc_channel_index >= 0 && ddc_channel_index < MAX_DDC_COUNT + 1) {
            __instances[ddc_channel_index] = this;
        }
#endif
    }

    SDR::~SDR() {
        finailize();
    }

    bool SDR::get_radio_control_info(const RadioControlInformation *&radio_control_info) const {
        radio_control_info = &__radio_control_info;
        return true;
    }

    bool SDR::set_frequency(int64_t value) {
        if (__ddc_channel_index == 0) {
            if (value == __frequency) {
                return true;
            }
            value = value < static_cast<int64_t>(__radio_control_info.minimum_frequency) ? static_cast<int64_t>(__radio_control_info.minimum_frequency)
                                                                                         : (value > static_cast<int64_t>(__radio_control_info.maximum_frequency) ? static_cast<int64_t>(__radio_control_info.maximum_frequency)
                                                                                                                                                                 : value);

            set_radio_frequency(value);

            if (!set_rf_frequency(value)) {
                return false;
            }
            if (!set_if_ddc(value, __bandwidth)) {
                return false;
            }
            // TODO: TBD, current valid remaining data in buffer
        } else {
            if (std::abs(value) > static_cast<int64_t>(__radio_control_info.bandwidth_control_info[0].bandwidth / 2)) {
                value = value > 0 ? __radio_control_info.bandwidth_control_info[0].bandwidth / 2 : -static_cast<int64_t>(__radio_control_info.bandwidth_control_info[0].bandwidth) / 2;
            }
            if (!set_if_ddc(value, __bandwidth)) {
                return false;
            }
        }

        __frequency = value;
        return true;
    }

    bool SDR::get_frequency(int64_t &value) {
        value = __frequency;
        return true;
    }

    bool SDR::set_frequencies(const int64_t *frequencies, uint32_t bandwith, const int32_t *antenna_codes, uint32_t count) {
        if (__ddc_channel_index == 0) {
            if (frequencies == nullptr || count <= 0) {
                return false;
            }

            if (__frequencies == nullptr || __frequency_count <= 0) {
                __frequencies.reset(new int64_t[count]);
                __frequency_count = count;
            }
            if (count > __frequency_count) {
                __frequencies.reset(new int64_t[count]);
                __frequency_count = count;
            }

            std::memcpy(__frequencies.get(), frequencies, sizeof(int64_t) * count);
            if (!set_rf_frequencies(reinterpret_cast<uint64_t *>(__frequencies.get()), antenna_codes, count)) {
                return false;
            }
            set_if_ddc(0, bandwith);
            return true;
        } else {
            return false;
        }
    }

    bool SDR::get_frequencies(const int64_t *&frequencies, uint32_t &count) const {
        frequencies = __frequencies.get();
        count = __frequency_count;
        return false;
    }

    bool SDR::set_bandwidth(uint64_t value) {
        uint32_t index = 0;
        for (; index < __radio_control_info.bandwidth_count; ++index) {
            if (value >= __radio_control_info.bandwidth_control_info[index].bandwidth) {
                break;
            }
        }

        // if (!reset_data_capture()) {
        //     return false;
        // }
        if (__ddc_channel_index == 0) {
            if (value == __bandwidth) {
                return true;
            }

            if (index != __bandwidth_index && __ddc_channel_index == 0) {
                if (!set_rf_bandwidth(__radio_control_info.bandwidth_control_info[index].bandwidth)) {
                    return false;
                }
            }
        }

        if (!set_if_bandwidth(__radio_control_info.bandwidth_control_info[index].bandwidth)) {
            return false;
        }
        if (!set_if_ddc(__frequency, __radio_control_info.bandwidth_control_info[index].bandwidth)) {
            return false;
        }

        __bandwidth_index = index;
        __bandwidth = __radio_control_info.bandwidth_control_info[index].bandwidth;

        // TODO: TBD, current valid remaining data in buffer

        return true;
    }

    bool SDR::get_bandwidth(uint64_t &value) {
        value = __bandwidth;
        return true;
    }

    bool SDR::set_radio_frequency_mode(RadioFrequencyMode value) {
        if (value == __radio_frequency_mode) {
            return true;
        }
        if (__ddc_channel_index == 0) {
            // if (!reset_data_capture()) {
            //     return false;
            // }
            if (!set_rf_mode(value)) {
                return false;
            }
            __radio_frequency_mode = value;
            return true;
        }
        return false;
    }

    bool SDR::get_radio_frequency_mode(RadioFrequencyMode &value) {
        value = __radio_frequency_mode;
        return true;
    }

    bool SDR::set_attenuation(int32_t value) {
        value = value < __radio_control_info.minimum_attenuation ? __radio_control_info.minimum_attenuation
                                                                 : (value > __radio_control_info.maximum_attenuation ? __radio_control_info.maximum_attenuation
                                                                                                                     : value);
        if (value == __attenuation) {
            return true;
        }

        if (__ddc_channel_index == 0) {
            if (!set_rf_if_attenuation(value)) {
                return false;
            }
            __attenuation = value;
            return true;
        }
        return false;
    }

    bool SDR::get_attenuation(int32_t &value) {
        value = __attenuation;
        return true;
    }

    bool SDR::set_sampling_rate(uint64_t value) {
        // TODO: TBD, not implemented yet
        return false;
    }

    bool SDR::get_sampling_rate(uint64_t &value) {
        value = __radio_control_info.bandwidth_control_info[__bandwidth_index].sampling_rate;
        return true;
    }

    bool SDR::set_sampling_mode(SamplingMode value) {
        if (__sdr_strategy == nullptr || !__sdr_strategy->set_sampling_mode(value)) {
            return false;
        }

        __sampling_mode = value;
        return true;
    }

    bool SDR::get_sampling_mode(SamplingMode &value) {
        value = __sampling_mode;
        return true;
    }

    bool SDR::set_sampling_data_type(SamplingDataType value) {
        if (__sdr_strategy == nullptr || !__sdr_strategy->set_sampling_data_type(value)) {
            return false;
        }
        __sampling_data_type = value;
        return true;
    }

    bool SDR::get_sampling_data_type(SamplingDataType &value) {
        value = __sampling_data_type;
        return true;
    }

    bool SDR::set_sampling_trigger_mode(SamplingTriggerMode value) {
        if (__sdr_strategy == nullptr || !__sdr_strategy->set_sampling_trigger_mode(value)) {
            return false;
        }

        __sampling_trigger_mode = value;
        return true;
    }

    bool SDR::get_sampling_trigger_mode(SamplingTriggerMode &value) {
        value = __sampling_trigger_mode;
        return true;
    }

    bool SDR::set_sampling_upside_down(bool value) {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->set_sampling_upside_down(value);
    }

    bool SDR::set_window_type_of_fft_mode(Window value) {
        if (__sdr_strategy == nullptr || !__sdr_strategy->set_window_type_of_fft_mode(value)) {
            return false;
        }

        __window = value;
        return true;
    }

    bool SDR::get_window_type_of_fft_mode(Window &value) {
        value = __window;
        return true;
    }

    bool SDR::set_detection_of_fft_mode(InnerDetection value, uint32_t time) {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        if (value == InnerDetection::Fast) {
            value = InnerDetection::Peak;
            time = 1;
        } else {
            time *= 1000; // ms -> us
        }

        if (!__sdr_strategy->set_detection_of_fft_mode(value, time)) {
            return false;
        }

        __detection = value;
        return true;
    }

    bool SDR::get_detection_of_fft_mode(InnerDetection &value) {
        value = __detection;
        return true;
    }

    bool SDR::set_data_count(uint32_t value) {
        float ratio = 0;
        if (!get_invalid_data_ratio(ratio)) {
            return false;
        }
        if (ratio >= 1 || ratio < 0) {
            return false;
        }
        auto invalid_data_count = static_cast<uint32_t>(value * ratio);
        if (__sdr_strategy == nullptr || !__sdr_strategy->set_data_count(value, invalid_data_count)) {
            return false;
        }

        return true;
    }

    bool SDR::get_invalid_data_ratio(float &value) {
        value = __invalid_data_ratio;
        return true;
    }

    bool SDR::get_level_correction(float &value) {
        if (__bandwidth_index >= 0 && __bandwidth_index < Configurator::get_instance().get_level_corrections().size()) {
            value = Configurator::get_instance().get_level_corrections()[__bandwidth_index];
            return true;
        } else if (__bandwidth_index < static_cast<uint32_t>(__radio_control_info.bandwidth_count)) {
            value = __radio_control_info.bandwidth_control_info[__bandwidth_index].invalid_data_ratio;
            return true;
        } else {
            return false;
        }
    }

    bool SDR::send_antenna_code(uint32_t port_number, AntennaType antenna_type, const int32_t *code, uint32_t code_length) const {
        return send_antenna_code_from_api(port_number, antenna_type, code, code_length);
    }

    bool SDR::initialize() {
        if (!__device_initialized) {
            for (auto index = 0; index < 3; ++index) {
                if (initialize_device()) {
                    __device_initialized = true;
                    break;
                }
            }
        }
        return __device_initialized ? initialize_rf() : false;
    }

    bool SDR::finailize() {
        if (!__device_initialized) {
            return true;
        }

        if (stop_from_api() && close_device_from_api()) {
#if defined(Z501BX) || defined(Z502AX)
            if (__ddc_channel_index >= 0 && __ddc_channel_index < MAX_DDC_COUNT + 1) {
                __instances[__ddc_channel_index] = nullptr;
            }
#endif
            return true;
        }
        return false;
    }

    bool SDR::start() {
        MutexLock lock(__parameter_mutex);
        if (__sampling_mode == SamplingMode::Continuous) {
            if (__running_in_continuous_mode_flag) {
                return true;
            }
            if (!start_from_api()) {
                return false;
            }
            __running_in_continuous_mode_flag = true;
            return true;
        }
        return false;
    }

    bool SDR::stop() {
        MutexLock lock(__parameter_mutex);
        if (__sampling_mode == SamplingMode::Continuous) {
            if (!__running_in_continuous_mode_flag) {
                return true;
            }
            if (!stop_from_api()) {
                return false;
            }
            __running_in_continuous_mode_flag = false;
            __circular_buffer_queue.clear();
            return true;
        }
        return false;
    }

    bool SDR::capture_data(uint8_t *buffer, uint32_t data_count, uint32_t &data_buffer_size, SamplingDataType data_type) {
        if (__sampling_trigger_mode != SamplingTriggerMode::MonitoringScan) {
            auto frequency_upside_down = get_data_upside_down() ? set_sampling_upside_down(true) : set_sampling_upside_down(false);
            if (!frequency_upside_down) {
                return false;
            }
        }

        if (data_type == SamplingDataType::FFT) {
            if (__sampling_trigger_mode != SamplingTriggerMode::MonitoringScan) {
                set_detection_of_fft_mode(InnerDetection::Fast);
            }
            set_window_type_of_fft_mode(Window::Hanning);
        }

        if (!set_sampling_data_type(data_type)) {
            return false;
        }

        auto data_size = data_type == SamplingDataType::IQ
                             ? sizeof(std::complex<int16_t>)
                             : (__sampling_trigger_mode == SamplingTriggerMode::DirectionFinding ? sizeof(std::complex<float>) :
#ifdef Z702DX
                                                                                                 sizeof(int32_t)
#else
                                                                                                 sizeof(float)
#endif
                               );

        auto requested_data_size = data_size * data_count;

        if (__sampling_mode == SamplingMode::Continuous) {
            __circular_buffer_queue.set_frame_size(requested_data_size);
            if (__circular_buffer_queue.pop(buffer, requested_data_size)) {
                data_buffer_size = requested_data_size;
                return true;
            } else {
                data_buffer_size = 0;
                // std::cerr << YELLOW << "Failed to pop data from circular buffer which may cause data loss" << RESET << std::endl;
                return false;
            }
        } else {
            if (requested_data_size > __buffer_size) {
                __buffer.reset(new uint8_t[requested_data_size]);
                __buffer_size = static_cast<uint32_t>(requested_data_size);
                std::memset(__buffer.get(), 0, sizeof(uint8_t) * __buffer_size);
            }

            if (!start_from_api()) {
                return false;
            }
            if (!__sampling_event.wait(SDR_SAMPLING_TIMEOUT)) {
                std::cerr << RED << "Channel: " << __ddc_channel_index << " sampling event timeout" << RESET << std::endl;
                if (!stop_from_api()) {
                    return false;
                }
                return false;
            }
            if (!__read_buffer_size || __read_buffer_size > data_size * data_count) {
                std::cerr << RED << "Read buffer size error" << RESET << std::endl;
                __read_buffer_size = 0;
                return false;
            }
            std::memcpy(buffer, __buffer.get(), __read_buffer_size);
            data_buffer_size = __read_buffer_size;
            __read_buffer_size = 0;
            return true;
        }
    }

    bool SDR::reset_data_capture() {
        return stop_from_api() && reset_device_from_api();
    }

    bool SDR::initialize_device() {
        if (!open_device_from_api()) {
            std::cerr << RED << "Open device failed" << RESET << std::endl;
            close_device_from_api();
            return false;
        }
        if (!reset_device_from_api()) {
            std::cerr << RED << "Reset device failed" << RESET << std::endl;
            return false;
        }
        return true;
    }

    bool SDR::initialize_rf() {
        stop_from_api();

        if (!set_sampling_mode(SamplingMode::Single)) {
            std::cerr << RED << "Set sampling mode failed" << RESET << std::endl;
        }

        if (!set_data_callback_handler_from_api(
#if defined(Z501BX) || defined(Z502AX)
                SDR::__data_callback_handlers[__ddc_channel_index]
#elif defined(Z702BX) || defined(Z702DX)
                [&](int ddc_channel_index, void *buffer, int buffer_size, bool overlapped) -> int {
                    return on_data_captured(ddc_channel_index, buffer, buffer_size, overlapped);
                }
#else
                [&](int ddc_channel_index, void *buffer, int buffer_size, bool overlapped) -> int {
                    return on_data_captured(ddc_channel_index, buffer, buffer_size, overlapped);
                }
#endif
                )) {
            std::cerr << RED << "Set data callback handler failed" << RESET << std::endl;
        }

        if (__ddc_channel_index == 0) {
            if (!set_rf_steady_time_from_api(Configurator::get_instance().get_stablization_period())) {
                std::cerr << RED << "Set rf steady time failed" << RESET << std::endl;
            }
            if (!set_bandwidth(20000000)) {
                std::cerr << RED << "Set bandwidth failed" << RESET << std::endl;
            }
            if (!set_frequency(500000000)) {
                std::cerr << RED << "Set frequency failed" << RESET << std::endl;
            }
            if (!set_attenuation(0)) {
                std::cerr << RED << "Set attenuation failed" << RESET << std::endl;
            }
            if (!set_radio_frequency_mode(RadioFrequencyMode::Normal)) {
                std::cerr << RED << "Set rf mode failed" << RESET << std::endl;
            }
        } else {
            if (!set_bandwidth(200000)) {
                std::cerr << RED << "Set bandwidth failed" << RESET << std::endl;
            }
            if (!set_frequency(0)) {
                std::cerr << RED << "Set frequency failed" << RESET << std::endl;
            }
        }
        return true;
    }

    int SDR::on_data_captured(int ddc_channel_index, void *buffer, int buffer_size, bool overlapped) {
        if (__ddc_channel_index == 0) {
            if (ddc_channel_index < static_cast<int32_t>(__ddc_channel_index) || ddc_channel_index >= static_cast<int32_t>(__ddc_channel_index) + DDC_START_INDEX) {
                std::cerr << RED << "DDC channel index error" << RESET << std::endl;
                return -1;
            }
        } else {
            if (ddc_channel_index != static_cast<int32_t>(__ddc_channel_index) + DDC_START_INDEX - 1) {
                std::cerr << RED << "DDC channel index error" << RESET << std::endl;
                return -1;
            }
        }

        if (!buffer || buffer_size <= 0) {
            std::cerr << RED << "Buffer error" << RESET << std::endl;
            return -1;
        }

        if (__sampling_mode == SamplingMode::Continuous) {
            if (__circular_buffer_queue.push(reinterpret_cast<uint8_t *>(buffer), buffer_size)) {
                return 0;
            } else {
                std::cerr << YELLOW << "Failed to push data to circular buffer queue which may cause data loss." << RESET << std::endl;
                return -1;
            }
        } else {
            if (buffer_size > static_cast<int32_t>(__buffer_size)) {
                std::cerr << RED << "Buffer size not matched error" << RESET << std::endl;
                return -1;
            }

            std::memcpy(__buffer.get(), buffer, buffer_size);
            __read_buffer_size = buffer_size;

            __sampling_event.set();
        }

        return 0;
    }

    bool SDR::set_radio_frequency(uint64_t frequency) {
        if (__ddc_channel_index != 0) {
            return false;
        }
        __radio_frequency = frequency;
        return true;
    }

    bool SDR::get_radio_frequency(uint64_t &frequency) {
        if (__radio_frequency == 0) {
            return false;
        }
        frequency = __radio_frequency;
        return true;
    }

    bool SDR::set_intermediate_frequency(uint64_t frequency) {
        if (__ddc_channel_index != 0) {
            return false;
        }
        __intermediate_frequency = frequency;
        return true;
    }

    bool SDR::get_intermediate_frequency(uint64_t &frequency) {
        if (__intermediate_frequency == 0) {
            return false;
        }
        frequency = __intermediate_frequency;
        return true;
    }

    bool SDR::get_data_upside_down() {
        if (!__frequency_bands_for_data_upside_down) {
            return false;
        }
        for (uint32_t index = 0; index < __frequency_band_count_for_data_upside_down; ++index) {
            if (__radio_frequency >= static_cast<int64_t>(__frequency_bands_for_data_upside_down[index][0]) && __radio_frequency < static_cast<int64_t>(__frequency_bands_for_data_upside_down[index][1])) {
                return true;
            }
        }
        return false;
    }

    bool SDR::get_data_upside_down_by_frequency(uint64_t frequency) {
        if (!__frequency_bands_for_data_upside_down) {
            return false;
        }
        for (uint32_t index = 0; index < __frequency_band_count_for_data_upside_down; ++index) {
            if (frequency >= __frequency_bands_for_data_upside_down[index][0] && frequency < __frequency_bands_for_data_upside_down[index][1]) {
                return true;
            }
        }
        return false;
    }

    bool SDR::reset_sampling_restarting_time() {
        __sampling_restarting_time = std::chrono::high_resolution_clock::now();
        return true;
    }

    bool SDR::get_sampling_restarting_time(std::chrono::time_point<std::chrono::high_resolution_clock> &value) {
        value = __sampling_restarting_time;
        return true;
    }

    bool SDR::get_stablization_period(uint32_t &value) {
        // if (!set_rf_steady_time_from_api(value)) {
        //     return false;
        // }
        value = __stablization_period;
        return true;
    }

    bool SDR::get_frequency_offset_ratio(float &value) {
        value = __frequency_offset_ratio;
        return true;
    }

    bool SDR::set_rf_code_from_api(uint64_t code, uint32_t code_bits_length) {
        auto rf_input_count = get_rf_input_count();
        auto rf_control_count = share_rf_local_oscillator() ? (__channel_count / rf_input_count + __channel_count % rf_input_count) : __channel_count;
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->set_rf_code(rf_control_count, code, code_bits_length);
    }

    bool SDR::get_rf_result_code_from_api(uint64_t code, uint32_t code_bits_length, uint64_t &result_code) {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->get_rf_result_code(code, code_bits_length, result_code);
    }

    bool SDR::set_rf_codes_from_api(const uint64_t *codes, const int32_t *antenna_codes, const uint8_t *sampling_upside_down, uint32_t count, uint32_t code_bits_length) {
        auto rf_input_count = get_rf_input_count();
        auto rf_control_count = share_rf_local_oscillator() ? (__channel_count / rf_input_count + __channel_count % rf_input_count) : __channel_count;
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->set_rf_codes(rf_control_count, codes, antenna_codes, sampling_upside_down, count, code_bits_length);
    }

    bool SDR::set_if_frequency_from_api(uint64_t frequency) {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->set_if_frequency(frequency);
    }

    bool SDR::set_if_bandwidth_from_api(uint64_t bandwidth) {
        if (__sdr_strategy == nullptr) {
            return false;
        }

        uint32_t index = 0;
        for (; index < __radio_control_info.bandwidth_count; ++index) {
            if (bandwidth >= __radio_control_info.bandwidth_control_info[index].bandwidth) {
                break;
            }
        }
        return __sdr_strategy->set_if_bandwidth(index) || __sdr_strategy->set_if_bandwidth(bandwidth);
    }

    bool SDR::open_device_from_api() {
        if (__device_initialized) {
            return true;
        }
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->open_device();
    }

    bool SDR::close_device_from_api() {
        if (__device_initialized) {
            return true;
        }
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->close_device();
    }

    bool SDR::reset_device_from_api() {
        if (__device_initialized) {
            return true;
        }
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->reset_device();
    }

    bool SDR::start_from_api() {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->start();
    }

    bool SDR::stop_from_api() {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->stop();
    }

    bool SDR::send_antenna_code_from_api(uint32_t port_number, AntennaType antenna_type, const int32_t *code, uint32_t code_length) const {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->send_antenna_code(port_number, antenna_type, code, code_length);
    }

    bool SDR::set_rf_steady_time_from_api(uint32_t time) {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->set_rf_steady_time(time);
    }

#if defined(Z501BX) || defined(Z502AX)
    bool SDR::set_data_callback_handler_from_api(pfnDataRecv handler) {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->set_data_callback_handler(handler);
    }
#elif defined(Z702BX) || defined(Z702DX)
    bool SDR::set_data_callback_handler_from_api(std::function<int(int, void *, int, bool)> handler) {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->set_data_callback_handler(handler);
    }
#else
    bool SDR::set_data_callback_handler_from_api(std::function<int(int, void *, int, bool)> handler) {
        if (__sdr_strategy == nullptr) {
            return false;
        }
        return __sdr_strategy->set_data_callback_handler(handler);
    }
#endif
}
