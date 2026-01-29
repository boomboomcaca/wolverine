/**
 * @file sdr_strategy.h
 * @author Chen Peng
 * @brief SDR control strategy base for different platform and architecture
 * @version 0.1
 * @date 2023-10-16
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_SDR_SDR_STRATEGY_H_
#define CORE_SDR_SDR_STRATEGY_H_

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "bll/common_enum.h"
#include "bll/common_macro.h"
#include <functional>

using namespace bll;

#if defined(Z501BX) || defined(Z502AX)
typedef DWORD (*pfnDataRecv)(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
#endif

namespace core {

    class SDRStrategy {
      protected:
        uint32_t __device_index;
        uint32_t __ddc_channel_index;
        SamplingMode __sampling_mode;
        SamplingDataType __sampling_data_type;
        SamplingTriggerMode __sampling_trigger_mode;
        Window __window_type_of_fft_mode;
        uint32_t __valid_data_count;
        uint32_t __invalid_data_count;
        uint32_t __rf_steady_time;
        uint64_t __frequency;
        uint64_t __bandwidth;
        uint32_t __bandwidth_index;

      public:
        SDRStrategy(uint32_t device_index, uint32_t ddc_channel_index);
        virtual ~SDRStrategy();

      public:
        virtual bool set_sampling_mode(SamplingMode value) = 0;
        virtual bool set_sampling_data_type(SamplingDataType value) = 0;
        virtual bool set_sampling_trigger_mode(SamplingTriggerMode mode) = 0;
        virtual bool set_sampling_upside_down(bool value) = 0;
        virtual bool set_window_type_of_fft_mode(Window value) = 0;
        virtual bool set_detection_of_fft_mode(InnerDetection value, uint32_t time) = 0; // time unit: us
        virtual bool set_data_count(uint32_t valid_count, uint32_t invalid_count) = 0;

        virtual bool open_device() = 0;
        virtual bool close_device() = 0;
        virtual bool reset_device() = 0;
        virtual bool start() = 0;
        virtual bool stop() = 0;
        virtual bool send_antenna_code(uint32_t port_number, AntennaType antenna_type, const int32_t *code, uint32_t code_length) const = 0;
        virtual bool set_rf_steady_time(uint32_t time) = 0;

#if defined(Z501BX) || defined(Z502AX)
        virtual bool set_data_callback_handler(pfnDataRecv handler) = 0;
#elif defined(Z702BX) || defined(Z702DX)
        virtual bool set_data_callback_handler(std::function<int(int, void *, int, bool)> handler) = 0;
#else
        virtual bool set_data_callback_handler(std::function<int(int, void *, int, bool)> handler) = 0;
#endif

        virtual bool set_rf_code(uint32_t rf_control_count, uint64_t code, uint32_t code_bits_length) = 0;
        virtual bool get_rf_result_code(uint64_t code, uint32_t code_bits_length, uint64_t &result_code) = 0;

        virtual bool set_rf_codes(uint32_t rf_control_count, const uint64_t *codes, const int32_t *antenna_codes, const uint8_t *sampling_upside_down, uint32_t count, uint32_t code_bits_length) = 0;

        virtual bool set_if_frequency(uint64_t frequency) = 0;
        virtual bool set_if_bandwidth(uint64_t bandwidth) = 0;
        virtual bool set_if_bandwidth(uint32_t bandwidth_index) = 0;
    };
}

#endif