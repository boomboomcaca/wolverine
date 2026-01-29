/**
 * @file driver.h
 * @author Chen Peng
 * @brief Mono (one-channel) and base radio monitoring and direction finding receiver control driver
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_DRIVER_DRIVER_H__
#define CORE_DRIVER_DRIVER_H__

#include "ant/antenna_controller.h"
#include "bll/cci_extension.h"
#include "bll/common_enum.h"
#include "bll/proto_struct.h"
#include "bll/scpi_extension.h"
#include "bll/stream_extension.h"
#include "core/sdr/sdr.h"
#include "misc/mutex_event.h"
#include "misc/mutex_queue.h"
#include "misc/semaphore.h"
#include <atomic>
#include <complex>
#include <mutex>
#include <thread>

using namespace bll;
using namespace ant;
using namespace misc;

namespace core {
    typedef struct {
        MediaType requested_media_type;
        MediaType operation_media_type;
        FrequencyMode frequency_mode;
        uint64_t frequency;
        uint64_t ddc_center_frequency;
        uint64_t start_frequency;
        uint64_t stop_frequency;
        uint64_t step_frequency;
        uint64_t span;
        uint64_t bandwidth;
        uint64_t demodulation_bandwidth;
        bool agc;
        int32_t attenuation;
        RadioFrequencyMode radio_frequency_mode;
        Window window;
        bool arc;
        uint64_t rbw;
        bool auto_pscan_bandwidth;
        uint64_t pscan_bandwidth;
        bool auto_pscan_step;
        bool fast_pscan;
        Demodulation demodulation;
        bool measure_squelch;
        int32_t measure_threshold;
        uint32_t measure_dwell_time;
        uint32_t measure_time;
        Detection measure_detection;
        uint32_t measure_bandwidth_xdb;
        uint32_t measure_bandwidth_beta;
        Demodulation measure_demodulation;
        DFindMode measure_dfind_mode;
        uint32_t measure_dfind_average_time;
        int32_t measure_dfind_level_threshold;
        int32_t measure_dfind_quality_threshold;
        uint64_t measure_dfind_bandwidth;
        uint64_t measure_dfind_rbw;
        uint32_t measure_dfind_spectrum_output_index;
        bool measure_signal;
        bool measure_signal_auto_threshold;
        int32_t measure_signal_threshold;
        int32_t measure_signal_threshold_tolerance;
        uint64_t measure_signal_concatenated_bandwidth;
        uint64_t measure_signal_minimum_bandwidth;
        uint64_t measure_signal_maximum_bandwidth;
        uint32_t mscan_count;
        MScanControlParameter mscan_control_parameter[MAX_MSCAN_COUNT];
        uint32_t mpscan_count;
        ScanControlParameter mpscan_control_parameter[MAX_MPSCAN_COUNT];
        uint32_t ddc_count;
        DDCControlParameter ddc_control_parameter[MAX_DDC_COUNT];
        bool aac;
        std::string selected_antenna_id;
        Polarization selected_antenna_polarization;
        bool calibrating_level;
        float calibrated_level;
        bool calibrating_spectrum;
        bool calibrating_dfind_character;
        int16_t current_calibrated_angle_of_dfind_character;
        bool calibrating_channels;
        bool gps_enabled;
        bool compass_enabled;
        bool power_enabled;
        uint64_t sampling_step;
    } DriverControlParameters;

    typedef struct {
        uint64_t counter;
        std::chrono::time_point<std::chrono::high_resolution_clock> next_measure_timestamp;
        std::chrono::time_point<std::chrono::high_resolution_clock> next_dwelling_timestamp;
        std::chrono::time_point<std::chrono::high_resolution_clock> next_dfind_timestamp;
        std::chrono::time_point<std::chrono::high_resolution_clock> next_scan_timestamp;
        uint32_t total_points;
        uint32_t points_per_channel;
        uint32_t invalid_points_per_channel;
        uint32_t scan_segment_index;
        uint32_t scan_point_index;
        bool ongoing_direction_finding;
        bool ongoing_tdoa;
        bool ongoing_fast_pscan;
        uint32_t fast_pscan_frequency_count;
        std::unique_ptr<int8_t[]> cached_scan_attenuation[MAX_MPSCAN_COUNT];
    } DriverSamplingState;

    typedef struct _DriverRealtimeState {
        uint64_t counter;
        std::chrono::time_point<std::chrono::high_resolution_clock> timestamp;
        uint32_t system_timestamp_seconds;
        uint32_t system_timestamp_nanoseconds;
        uint32_t gps_timestamp_seconds;
        uint32_t gps_timestamp_nanoseconds;
        int64_t frequency;
        uint64_t bandwidth;
        uint64_t sampling_rate;
        uint64_t sampling_rate_for_ddc;
        int32_t attenuation;
        uint32_t scan_segment_index;
        uint32_t scan_point_index;
        float minimum_level;
        float average_level;
        float maximum_level;
        float calibrated_level_of_current_frequency;
        uint32_t total_points;
        uint32_t points_per_channel;
        uint32_t invalid_points_per_channel;
        bool is_amplitude_overflow;
        bool is_data_upside_down;
        bool ongoing_dwelling;
        bool ongoing_measuring;
        bool ongoing_pan_dfinding_measuring;
        bool ongoing_direction_finding;
        bool ongoing_tdoa;
        bool ongoing_fast_pscan;
        bool is_fft_valid;
        bool is_direction_finding_valid;
        SamplingDataTypeEx sampling_data_type;
        // std::unique_ptr<std::complex<short>[]> buffer;
        std::unique_ptr<uint8_t[]> buffer;
        std::unique_ptr<uint8_t[]> buffer_for_ddc;
        bool is_ddc_valid;
        std::unique_ptr<float[]> window_buffer;
        float window_coe;
        std::unique_ptr<float[]> temp_unary_r_fft_buffer;
        std::unique_ptr<std::complex<float>[]> temp_unary_c_fft_buffer;
        std::unique_ptr<std::complex<float>[]> temp_compound_c_fft_buffer;
        CCIExtension *cci;
        uint32_t channel_count;
        uint32_t antenna_elem_count;
        uint32_t dfind_character_count;
        uint32_t dfind_group_count;

        std::unique_ptr<_DriverRealtimeState> next;
    } DriverRealtimeState;

    typedef struct {
        std::unique_ptr<uint8_t[]> if_buffer_front;
        std::unique_ptr<uint8_t[]> audio_buffer_front;
        std::unique_ptr<uint8_t[]> measure_buffer_front;
        std::unique_ptr<uint8_t[]> scan_buffer_front;
        uint8_t *if_buffer_rear;
        uint8_t *audio_buffer_rear;
        uint8_t *measure_buffer_rear;
        uint8_t *scan_buffer_rear;
    } DriverStreamedData;

    typedef struct {
        uint32_t level_counter;
        float level_sum;

        uint32_t scan_level_counter;
        float scan_level_sum;

        uint32_t scan_counter;
        std::unique_ptr<float[]> scan_buffer;

        uint32_t spectrum_counter;
        std::unique_ptr<float[]> spectrum_buffer;

        /**
         * @brief Fixed direction finding
         */
        uint32_t dfind_counter;
        std::unique_ptr<std::complex<float>[]> temp_dfind_buffer;
        std::unique_ptr<std::complex<float>[]> dfind_buffer;
        /**
         * @brief Panoramic or scanning direction finding
         */
        std::unique_ptr<uint32_t[]> dfpan_counter;
        std::unique_ptr<std::complex<float>[]> temp_dfpan_buffer;
        std::unique_ptr<std::complex<float>[]> dfpan_buffer;

        std::complex<int16_t> fm_raw_iq_point;
        std::complex<int16_t> ddc_fm_raw_iq_point[MAX_DDC_COUNT];
        std::unique_ptr<float[]> fir256_buffer;
        std::unique_ptr<float[]> ddc_fir256_buffer[MAX_DDC_COUNT];
        std::unique_ptr<std::complex<int16_t>[]> fir256_c_buffer;
        uint64_t audio_sampling_rate;
        std::unique_ptr<int16_t[]> audio_buffer;
        uint32_t valid_audio_data_count;
        uint64_t dfind_calibration_frequency;
        std::unique_ptr<float[]> dfind_calibration_buffer;
        std::unique_ptr<float[]> dfind_correlation_buffer;
    } DriverAggregatedParameters;

    typedef class Driver : public ScpiExtension {
      public:
        Driver(SDR &sdr, AntennaController &antenna_controller);
        virtual ~Driver();

      public:
        virtual const uint32_t get_channel_count() const { return 1; }

      public:
        bool initialize();
        bool finalize();

      private:
        bool initialize_data_process_handlers();
        bool initialize_ddc();
        bool initialize_aac_process();
        bool initialize_calibration_data();

      private:
        bool reset_buffers();

        bool get_sampling_frequency_and_bandwidth(uint64_t &frequency, uint64_t &bandwidth);
        bool get_sampling_points_per_channel(uint32_t &points_per_channel);

        bool transit_antenna_switch(uint64_t frequency, AntennaType antenna_type);

        bool update_sampling_state();

      private:
        void transit_all_thread_states();
        void transit_main_thread_state();
        void transit_ddc_thread_state();
        void transit_audio_thread_state();

        void main_sampling_callback();
        void main_operation_callback();
        void preset_next_frequency(DriverRealtimeState *drs);

        void ddc_processing_callback(uint32_t ddc_start_index, uint32_t ddc_end_index);
        void audio_demodulating_callback(uint32_t ddc_index);

      protected:
        virtual bool begin_process(DriverRealtimeState *drs);
        virtual bool end_process(DriverRealtimeState *drs);

        /**
         * @brief These are the common monitoring methods for all drivers which could be implemented directly by the base class.
         * @remarks All the methods below will have to read data and state of member variables of this class, at least such as
         * 1) __dcp,
         * 2) __dss,
         * 3) __dsd,
         * 4) __dap.
         */
        virtual bool process_iq(DriverRealtimeState *drs);
        virtual bool process_tdoa(DriverRealtimeState *drs);
        virtual bool process_level(DriverRealtimeState *drs);
        virtual bool process_spectrum(DriverRealtimeState *drs);
        virtual bool process_audio(DriverRealtimeState *drs);
        virtual bool process_itu(DriverRealtimeState *drs);
        virtual bool process_fscan(DriverRealtimeState *drs);
        virtual bool process_mscan(DriverRealtimeState *drs);
        virtual bool process_pscan(DriverRealtimeState *drs);
        virtual bool process_fast_pscan(DriverRealtimeState *drs);

      private:
        bool process_spectrum_with_r_fft(DriverRealtimeState *drs);
        bool process_pscan_with_r_fft(DriverRealtimeState *drs);
        bool process_fast_pscan_with_r_fft(DriverRealtimeState *drs);

        /**
         * @remarks it is required for derived direction finder drivers to override these methods.
         */
        inline virtual bool process_dfind(DriverRealtimeState *drs) { return false; }
        inline virtual bool process_dfpan(DriverRealtimeState *drs) { return false; }
        inline virtual bool process_dfscan(DriverRealtimeState *drs) { return false; }
        inline virtual bool process_sse(DriverRealtimeState *drs) { return false; }

      public:
        /**
         * @brief transmission and media data override;
         */
        bool attach_port(Transmission transmission, std::unique_ptr<StreamExtension> stream) override;
        bool set_media(MediaType media_data) override;

      public:
        /**
         * @brief radio information and global frequency control
         */
        bool get_system_info(std::string &system_info) override;
        bool get_system_version(std::string &system_version) override;
        bool get_system_radio_info(const RadioControlInformation *&value) override;

      public:
        /**
         * @brief radio frequency control
         */
        bool set_frequency(uint64_t value) override; // unit: Hz
        bool get_frequency(uint64_t &value) override;
        bool set_frequency_mode(FrequencyMode frequency_mode) override;
        bool get_frequency_mode(FrequencyMode &frequency_mode) override;
        bool set_span(uint64_t value) override; // unit: Hz
        bool get_span(uint64_t &value) override;
        bool set_bandwidth(uint64_t value) override; // unit: Hz
        bool get_bandwidth(uint64_t &value) override;
        bool set_radio_frequency_mode(RadioFrequencyMode value) override;
        bool get_radio_frequency_mode(RadioFrequencyMode &value) override;
        bool set_agc(bool value) override;
        bool get_agc(bool &value) override;
        bool set_attenuation(int32_t value) override; // unit: dB, and negative value means gain
        bool get_attenuation(int32_t &value) override;

      public:
        /**
         * @brief calculation control
         */
        bool set_arc(bool value) override;
        bool get_arc(bool &value) override;
        bool set_rbw(uint64_t value) override;
        bool get_rbw(uint64_t &value) override;
        bool get_sbw(uint64_t &value) override;
        bool set_pscan_bandwidth(uint64_t value) override;  // unit: Hz
        bool get_pscan_bandwidth(uint64_t &value) override; // unit: Hz
        bool set_pscan_bandwidth_auto(bool value) override;
        bool get_pscan_bandwidth_auto(bool &value) override;
        bool set_pscan_step_auto(bool value) override;
        bool get_pscan_step_auto(bool &value) override;
        bool set_pscan_fast(bool value) override;
        bool get_pscan_fast(bool &value) override;

      public:
        /**
         * @brief demodulation
         */
        bool set_demodulation(Demodulation value) override;
        bool get_demodulation(Demodulation &value) override;
        bool set_demodulation_bandwidth(uint64_t value) override;  // unit: Hz
        bool get_demodulation_bandwidth(uint64_t &value) override; // unit: Hz

      public:
        /**
         * @brief measurement
         */
        bool set_measure_squelch(bool value) override;
        bool get_measure_squelch(bool &value) override;
        bool set_measure_threshold(int32_t value) override;
        bool get_measure_threshold(int32_t &value) override;
        bool set_measure_dwell_time(uint32_t value) override;
        bool get_measure_dwell_time(uint32_t &value) override;
        bool set_measure_time(uint32_t value) override;
        bool get_measure_time(uint32_t &value) override;
        bool set_measure_detection(Detection value) override;
        bool get_measure_detection(Detection &value) override;
        bool set_measure_bandwidth_xdb(uint32_t value) override;
        bool get_measure_bandwidth_xdb(uint32_t &value) override;
        bool set_measure_bandwidth_beta(uint32_t value) override;
        bool get_measure_bandwidth_beta(uint32_t &value) override;
        bool set_measure_demodulation(Demodulation value) override;
        bool get_measure_demodulation(Demodulation &value) override;

      public:
        /**
         * @brief direction finding control
         */
        bool set_measure_dfind_mode(DFindMode value) override;
        bool get_measure_dfind_mode(DFindMode &value) override;
        bool set_measure_dfind_average_time(uint32_t value) override; // unit: ms
        bool get_measure_dfind_average_time(uint32_t &value) override;
        bool set_measure_dfind_level_threshold(int32_t value) override; // unit: dBuV
        bool get_measure_dfind_level_threshold(int32_t &value) override;
        bool set_measure_dfind_quality_threshold(int32_t value) override; // unit: 1%
        bool get_measure_dfind_quality_threshold(int32_t &value) override;
        bool set_measure_dfind_bandwidth(uint64_t value) override; // unit: Hz, only available for one single signal
        bool get_measure_dfind_bandwidth(uint64_t &value) override;
        bool set_measure_dfind_rbw(uint64_t value) override; // unit: Hz, available for signals in wide band.
        bool get_measure_dfind_rbw(uint64_t &value) override;
        bool set_measure_dfind_spectrum_output(uint32_t value) override;
        bool get_measure_dfind_spectrum_output(uint32_t &value) override;

      public:
        /**
         * @brief signal detection control
         */
        bool set_measure_signal(bool value) override;
        bool get_measure_signal(bool &value) override;
        bool set_measure_signal_threshold(int32_t value) override;
        bool get_measure_signal_threshold(int32_t &value) override;
        bool set_measure_signal_threshold_auto(bool value) override;
        bool get_measure_signal_threshold_auto(bool &value) override;
        bool set_measure_signal_threshold_tolerance(int32_t value) override;
        bool get_measure_signal_threshold_tolerance(int32_t &value) override;
        bool set_measure_signal_bandwidth_concatenation(uint64_t value) override;
        bool get_measure_signal_bandwidth_concatenation(uint64_t &value) override;
        bool set_measure_signal_bandwidth_minimum(uint64_t value) override;
        bool get_measure_signal_bandwidth_minimum(uint64_t &value) override;
        bool set_measure_signal_bandwidth_maximum(uint64_t value) override;
        bool get_measure_signal_bandwidth_maximum(uint64_t &value) override;

      public:
        /**
         * @brief scan control
         */
        bool set_start_frequency(uint64_t value) override; // unit: Hz
        bool get_start_frequency(uint64_t &value) override;
        bool set_stop_frequency(uint64_t value) override; // unit: Hz
        bool get_stop_frequency(uint64_t &value) override;
        bool set_step_frequency(uint64_t value) override; // unit: Hz
        bool get_step_frequency(uint64_t &value) override;

      public:
        /**
         * @brief mscan control
         */
        bool set_mscan_count(uint32_t value) override;
        bool get_mscan_count(uint32_t &value) override;
        bool set_mscan_content(uint32_t index, const MScanControlParameter &value) override;
        bool get_mscan_content(uint32_t index, const MScanControlParameter *&value) override;

        /**
         * @brief mpscan control
         */
        bool set_mpscan_count(uint32_t value) override;
        bool get_mpscan_count(uint32_t &value) override;
        bool set_mpscan_content(uint32_t index, const ScanControlParameter &value) override;
        bool get_mpscan_content(uint32_t index, const ScanControlParameter *&value) override;

      public:
        /**
         * @brief //ddc control
         */
        bool set_ddc_count(uint32_t value) override;
        bool get_ddc_count(uint32_t &value) override;
        bool set_ddc_content(uint32_t index, const DDCControlParameter &value) override;
        bool get_ddc_content(uint32_t index, const DDCControlParameter *&value) override;

      public:
        /**
         * @brief antenna control
         */
        bool add_antenna(const AntennaInfo &antenna_info) override;
        bool remove_antenna(const std::string &antenna_id) override;
        bool get_antenna_id(std::vector<std::string> &value) override;
        bool get_antenna_info(const std::string &antenna_id, AntennaInfo *&value) override;
        bool select_antenna(const std::string &antenna_id) override;
        bool get_selected_antenna(std::string &antenna_id, std::string &antenna_name) override;
        bool set_aac(bool value) override;
        bool get_aac(bool &value) override;
        bool set_polarization(Polarization value) override;
        bool get_polarization(Polarization &value) override;

      public:
        /**
         * @brief calibration control
         */
        bool set_level_calibration(bool value) override;
        bool get_level_calibration(bool &value) override;
        bool set_value_of_level_calibration(int16_t value) override;
        bool get_value_of_level_calibration(int16_t &value) override;
        bool set_spectrum_calibration(bool value) override;
        bool get_spectrum_calibration(bool &value) override;
        bool set_dfind_character_calibration(bool value) override;
        bool get_dfind_character_calibration(bool &value) override;
        bool set_angle_of_dfind_calibration(int16_t value) override;
        bool get_angle_of_dfind_calibration(int16_t &value) override;
        bool set_channel_calibrations(bool value) override;
        bool get_channel_calibrations(bool &value) override;

      public:
        /**
         * @brief device
         */
        bool set_device_gps_enable(bool value) override;
        bool get_device_gps_enable(bool &value) override;
        bool set_device_compass_enable(bool value) override;
        bool get_device_compass_enable(bool &value) override;
        bool set_device_power_enable(bool value) override;
        bool get_device_power_enable(bool &value) override;

      protected:
        DriverControlParameters __dcp;                                 // __driver_control_parameters
        DriverAggregatedParameters __dap;                              // __driver_aggregated_parameters
        DriverSamplingState __dss;                                     // __driver_sampling_state
        DriverStreamedData __dsd;                                      // __driver_streamed_data
        std::unique_ptr<DriverRealtimeState> __drs;                    // __driver_realtime_state
        std::vector<std::function<void(DriverRealtimeState *)>> __dph; // __data_process_handlers

      protected:
        const std::chrono::time_point<std::chrono::high_resolution_clock> __reset_timestamp;
        const RadioControlInformation *__radio_control_information;
        Antenna *__selected_antenna;

      private:
        std::thread __main_sampling_thread;
        std::thread __main_operation_thread;
        std::thread __ddc_processing_thread[MAX_DDC_THREAD_COUNT];
        std::thread __audio_demodulating_thread;

      private:
        MutexEvent __keep_running_event;
        MutexEvent __keep_main_sampling_nonsuspendable_event;
        MutexEvent __keep_main_operation_nonsuspendable_event;
        MutexEvent __keep_ddc_nonsuspendable_event;
        MutexEvent __keep_audio_nonsuspendable_event;

      private:
        Semaphore __main_sampling_semaphore;
        Semaphore __main_operation_semaphore;

        std::mutex __control_parameter_mutex;
        std::mutex __main_sampling_mutex;
        std::mutex __main_operation_mutex;
        std::mutex __ddc_processing_mutex;

      private:
        MutexQueue<std::string> __queue[3]; // 0 - GPS queue, 1 - Compass queue, 2 - Power queue

      private:
        std::unique_ptr<float> __level_calibration_buffer;
        std::unique_ptr<float> __spectrum_calibration_buffer;

      private:
        std::unique_ptr<SDR> __ddc_sdr[MAX_DDC_COUNT];
        SDR &__sdr;
        AntennaController &__antenna_controller;

      protected:
        std::mutex __if_buffer_mutex;
        std::mutex __audio_buffer_mutex;
        std::mutex __measure_buffer_mutex;
        std::mutex __scan_buffer_mutex;

      protected:
        std::unique_ptr<StreamExtension> __if_data_stream;
        std::unique_ptr<StreamExtension> __audio_data_stream;
        std::unique_ptr<StreamExtension> __measure_data_stream;
        std::unique_ptr<StreamExtension> __scan_data_stream;
        std::unique_ptr<StreamExtension> __ddc_data_stream;
        std::unique_ptr<StreamExtension> __device_data_stream;
    } MonoDriver;
}

#endif