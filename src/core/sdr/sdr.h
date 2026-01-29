/**
 * @file sdr.h
 * @author Chen Peng
 * @brief Radio frequency control and intermediate frequency (IF) sampling (wrapped in FPGA) for general SDR.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_SDR_SDR_H__
#define CORE_SDR_SDR_H__

#include "bll/common_enum.h"
#include "bll/common_macro.h"
#include "bll/common_struct.h"
#include "bll/proto_enum.h"
#include "bll/switch_extension.h"
#include "misc/circular_buffer_queue.h"
#include "misc/mutex_event.h"
#include "sdr_strategy.h"
#include <chrono>
#include <cstdint>
#include <functional>

using namespace bll;
using namespace misc;

namespace core {
    class SDR : public SwitchExtension {
      public:
        SDR(std::unique_ptr<SDRStrategy> sdr_strategy,
            uint32_t device_index,
            uint32_t ddc_channel_index,
            const RadioControlInformation &radio_control_info,
            const uint64_t (*frequency_band_for_data_upside_down)[2],
            uint32_t frequency_band_count_for_data_upside_down);
        virtual ~SDR();

      public:
        bool get_radio_control_info(const RadioControlInformation *&radio_control_info) const;

      public:
        bool set_frequency(int64_t value);
        bool get_frequency(int64_t &value);
        bool set_frequencies(const int64_t *frequencies, uint32_t bandwidth, const int32_t *antenna_codes, uint32_t count);
        bool get_frequencies(const int64_t *&frequencies, uint32_t &count) const;
        bool set_bandwidth(uint64_t value);
        bool get_bandwidth(uint64_t &value);
        bool set_radio_frequency_mode(RadioFrequencyMode value);
        bool get_radio_frequency_mode(RadioFrequencyMode &value);
        bool set_attenuation(int32_t value);
        bool get_attenuation(int32_t &value);
        bool set_sampling_rate(uint64_t value);
        bool get_sampling_rate(uint64_t &value);

      public:
        bool set_sampling_mode(SamplingMode value);
        bool get_sampling_mode(SamplingMode &value);
        bool set_sampling_data_type(SamplingDataType value);
        bool get_sampling_data_type(SamplingDataType &value);
        bool set_sampling_trigger_mode(SamplingTriggerMode value);
        bool get_sampling_trigger_mode(SamplingTriggerMode &value);
        bool set_sampling_upside_down(bool value);
        bool set_window_type_of_fft_mode(Window value);
        bool get_window_type_of_fft_mode(Window &value);
        bool set_detection_of_fft_mode(InnerDetection value, uint32_t time = 0); // time is in milliseconds
        bool get_detection_of_fft_mode(InnerDetection &value);                   // time is in milliseconds

        bool set_data_count(uint32_t value);
        bool get_invalid_data_ratio(float &value);
        bool get_level_correction(float &value);

      public:
        bool send_antenna_code(uint32_t port_number, AntennaType antenna_type, const int32_t *code, uint32_t code_length) const override;

      public:
        bool initialize();
        bool finailize();
        bool start();                                                                                                                           // only available for continuous sampling mode.
        bool stop();                                                                                                                            // only available for continuous sampling mode.
        bool capture_data(uint8_t *buffer, uint32_t data_count, uint32_t &data_buffer_size, SamplingDataType data_type = SamplingDataType::IQ); // data_count refers to the number of samples (I/Q or fft complex pairs) not bytes, and data_buffer_size is the actual number of bytes captured
        bool reset_data_capture();

      private:
        bool initialize_device();
        bool initialize_rf();
        int on_data_captured(int ddc_channel_index, void *buffer, int buffer_size, bool overlapped); // work with capture_data and reset_data_capture and sync with a mutex or semaphore

      protected:
        bool set_radio_frequency(uint64_t frequency);
        bool get_radio_frequency(uint64_t &frequency);
        bool set_intermediate_frequency(uint64_t frequency);
        bool get_intermediate_frequency(uint64_t &frequency);
        bool get_data_upside_down();
        bool get_data_upside_down_by_frequency(uint64_t frequency);

      public:
        virtual uint32_t get_rf_input_count() const = 0;
        virtual bool share_rf_local_oscillator() const = 0;

      protected:
        bool reset_sampling_restarting_time();
        bool get_sampling_restarting_time(std::chrono::time_point<std::chrono::high_resolution_clock> &value);
        bool get_stablization_period(uint32_t &value);
        bool get_frequency_offset_ratio(float &value);

      protected:
        virtual bool set_rf_frequency(uint64_t frequency) = 0;                                                          // call set_rf_code_from_api in derived class
        virtual bool set_rf_frequencies(const uint64_t *frequencies, const int32_t *antenna_codes, uint32_t count) = 0; // call set_rf_codes_from_api in derived class
        virtual bool set_rf_if_attenuation(int32_t attenuation) = 0;                                                    // call set_rf_code_from_api in derived class
        virtual bool set_rf_mode(RadioFrequencyMode mode) = 0;                                                          // call set_rf_code_from_api in derived class
        /**
         * @brief RF and IF share the same high-level value of bandwith,
         * while the bandwidth will translated into different values (integer code) for RF and IF control boardcards
         */
        virtual bool set_rf_bandwidth(uint64_t bandwidth) = 0; // call set_rf_code_from_api in derived class

        virtual bool set_rf(uint64_t frequency, int32_t attenuation, RadioFrequencyMode mode, uint64_t bandwidth) = 0;     // call set_rf_code_from_api in derived class
        virtual bool get_rf(uint64_t &frequency, int32_t &attenuation, RadioFrequencyMode &mode, uint64_t &bandwidth) = 0; // call get_rf_result_code_from_api in derived class

        virtual bool get_rf_temperature(float &value) = 0; // call get_rf_result_code_from_api in derived class

        /**
         * @remark The frequency parameter is the RF frequency, not the IF frequency. And bandwidth here is the IF bandwidth.
         * Most RFs only have one to three IF (intermediate frequency) outputs like 70MHz or 76.8MHz, while more RF (radio frequency) could be set as an input.
         * Similarly, most of them only have one to three RF bandwidths and more IF bandwidths.
         * And Everytime RF frequency or IF bandwidth will take effects on the underlying IF frequency, when either of them is changed.
         * So, here requires the RF frequency and IF bandwidth to be set at the same time.
         */
        virtual bool set_if_ddc(int64_t frequency, uint64_t bandwidth) = 0; // call set_if_bandwidth_from_api and set_if_frequency_from_api in derived class
        /**
         * @remarks RF and IF share the same high-level value of bandwith,
         * while the value of bandwidth will be transcoded into different values (integer code) which represent the width of ADC sampling window for IF control boardcards.
         * For example, the tuple (40000000, 51200000, 0) means if the bandwidth is set to 40MHz, it will infer the ADC sampling window is 51.2MHz and the transcoder code is 0. And 0 will be passed to the IF control boardcard.
         */
        virtual bool set_if_bandwidth(uint64_t bandwidth) = 0; // call set_if_bandwidth_from_api in derived class

      protected:
        /**
         * @brief Wrapped APIs will be used for derived classes
         */
        bool set_rf_code_from_api(uint64_t code, uint32_t code_bits_length);
        bool get_rf_result_code_from_api(uint64_t code, uint32_t code_bits_length, uint64_t &result_code);

        bool set_rf_codes_from_api(const uint64_t *codes, const int32_t *antenna_codes, const uint8_t *sampling_upside_down, uint32_t count, uint32_t code_bits_length);

        bool set_if_frequency_from_api(uint64_t frequency);
        bool set_if_bandwidth_from_api(uint64_t bandwidth);

      private:
        /**
         * @brief wrapped APIs will be used for base class.
         */
        bool open_device_from_api();
        bool close_device_from_api();
        bool reset_device_from_api();
        bool start_from_api();
        bool stop_from_api();
        bool send_antenna_code_from_api(uint32_t port_number, AntennaType antenna_type, const int32_t *code, uint32_t code_length) const;
        bool set_rf_steady_time_from_api(uint32_t time);
        bool set_data_callback_handler_from_api(
#if defined(Z501BX) || defined(Z502AX)
            pfnDataRecv handler
#elif defined(Z702BX) || defined(Z702DX)
            std::function<int(int, void *, int, bool)> handler
#else
            std::function<int(int, void *, int, bool)> handler
#endif
        );

      private:
        MutexEvent __sampling_event;
        uint32_t __buffer_size;
        uint32_t __read_buffer_size;
        std::unique_ptr<uint8_t[]> __buffer;

      protected:
        uint32_t __device_index;
        uint32_t __ddc_channel_index;

        const RadioControlInformation &__radio_control_info;

        const uint64_t (*__frequency_bands_for_data_upside_down)[2];
        uint32_t __frequency_band_count_for_data_upside_down;

      private:
        int64_t __frequency;
        uint64_t __bandwidth;
        uint32_t __bandwidth_index;
        RadioFrequencyMode __radio_frequency_mode;
        int32_t __attenuation;
        std::unique_ptr<int64_t[]> __frequencies;
        uint32_t __frequency_count;

        SamplingMode __sampling_mode;
        SamplingDataType __sampling_data_type;
        SamplingTriggerMode __sampling_trigger_mode;
        Window __window;
        InnerDetection __detection;

        std::chrono::time_point<std::chrono::high_resolution_clock> __sampling_restarting_time; // update to now() by get_sampling_restarting_time() when every rf control function is called.

      private:
        /**
         * @remarks The following variables are set by configuration
         */
        uint32_t __channel_count;
        int32_t __stablization_period; //  in microseconds (us)
        float __invalid_data_ratio;
        float __frequency_offset_ratio;

      private:
        static bool __device_initialized;
        static uint64_t __radio_frequency;
        static uint64_t __intermediate_frequency;

#if defined(Z501BX) || defined(Z502AX)
      private:
        static SDR *__instances[MAX_DDC_COUNT + 1];
        static pfnDataRecv __data_callback_handlers[MAX_DDC_COUNT + 1];

      private:
        static DWORD data_callback_generic(uint32_t instance_index, char *buffer, unsigned long buffer_size, unsigned long remaining_size);

      private:
        friend DWORD data_callback_master(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
        friend DWORD data_callback_slave1(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
        friend DWORD data_callback_slave2(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
        friend DWORD data_callback_slave3(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
        friend DWORD data_callback_slave4(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
        friend DWORD data_callback_slave5(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
        friend DWORD data_callback_slave6(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
        friend DWORD data_callback_slave7(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
        friend DWORD data_callback_slave8(char *buffer, unsigned long buffer_size, unsigned long remaining_size);
#endif
      private:
        std::unique_ptr<SDRStrategy> __sdr_strategy;

      private:
        std::mutex __parameter_mutex;
        bool __running_in_continuous_mode_flag;
        CircularBufferQueue __circular_buffer_queue;
    };
}

#endif