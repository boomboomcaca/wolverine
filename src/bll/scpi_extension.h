/**
 * @file scpi_extension.h
 * @author Chen Peng
 * @brief Abstract SCPI extension class providing SCPI interfaces.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef BLL_SCPI_EXTENSION_H__
#define BLL_SCPI_EXTENSION_H__

#include "common_struct.h"
#include "proto_enum.h"
#include "stream_extension.h"
#include <cstdint>

namespace bll {
    class ScpiExtension {
      public:
        ScpiExtension();
        virtual ~ScpiExtension();

      public:
        /**
         * @brief transmission and media data;
         */
        virtual bool attach_port(Transmission transmission, std::unique_ptr<StreamExtension> stream) = 0;
        virtual bool set_media(MediaType media_data) = 0;

      public:
        /**
         * @brief radio information and global frequency control
         */
        virtual bool get_system_info(std::string &system_info) = 0;
        virtual bool get_system_version(std::string &system_version) = 0;
        virtual bool get_system_radio_info(const RadioControlInformation *&value) = 0;

      public:
        /**
         * @brief radio frequency control
         */
        virtual bool set_frequency(uint64_t value) = 0; // unit: Hz
        virtual bool get_frequency(uint64_t &value) = 0;
        virtual bool set_frequency_mode(FrequencyMode frequency_mode) = 0;
        virtual bool get_frequency_mode(FrequencyMode &frequency_mode) = 0;
        virtual bool set_span(uint64_t value) = 0; // unit: Hz
        virtual bool get_span(uint64_t &value) = 0;
        virtual bool set_bandwidth(uint64_t value) = 0; // unit: Hz
        virtual bool get_bandwidth(uint64_t &value) = 0;
        virtual bool set_radio_frequency_mode(RadioFrequencyMode value) = 0;
        virtual bool get_radio_frequency_mode(RadioFrequencyMode &value) = 0;
        virtual bool set_agc(bool value) = 0;
        virtual bool get_agc(bool &value) = 0;
        virtual bool set_attenuation(int32_t value) = 0; // unit: dB, and negative value means gain
        virtual bool get_attenuation(int32_t &value) = 0;

      public:
        /**
         * @brief calculation
         */
        virtual bool set_arc(bool value) = 0;
        virtual bool get_arc(bool &value) = 0;
        virtual bool set_rbw(uint64_t value) = 0; // unit: Hz
        virtual bool get_rbw(uint64_t &value) = 0;
        virtual bool get_sbw(uint64_t &value) = 0;
        virtual bool set_pscan_bandwidth(uint64_t value) = 0;  // unit: Hz
        virtual bool get_pscan_bandwidth(uint64_t &value) = 0; // unit: Hz
        virtual bool set_pscan_bandwidth_auto(bool value) = 0;
        virtual bool get_pscan_bandwidth_auto(bool &value) = 0;
        virtual bool set_pscan_step_auto(bool value) = 0;
        virtual bool get_pscan_step_auto(bool &value) = 0;
        virtual bool set_pscan_fast(bool value) = 0;
        virtual bool get_pscan_fast(bool &value) = 0;

      public:
        /**
         * @brief demodulation
         */
        virtual bool set_demodulation(Demodulation value) = 0;
        virtual bool get_demodulation(Demodulation &value) = 0;
        virtual bool set_demodulation_bandwidth(uint64_t value) = 0; // unit: Hz
        virtual bool get_demodulation_bandwidth(uint64_t &value) = 0;

      public:
        /**
         * @brief measurement
         */
        virtual bool set_measure_squelch(bool value) = 0;
        virtual bool get_measure_squelch(bool &value) = 0;
        virtual bool set_measure_threshold(int32_t value) = 0;
        virtual bool get_measure_threshold(int32_t &value) = 0;
        virtual bool set_measure_dwell_time(uint32_t value) = 0;
        virtual bool get_measure_dwell_time(uint32_t &value) = 0;
        virtual bool set_measure_time(uint32_t value) = 0;
        virtual bool get_measure_time(uint32_t &value) = 0;
        virtual bool set_measure_detection(Detection value) = 0;
        virtual bool get_measure_detection(Detection &value) = 0;
        virtual bool set_measure_bandwidth_xdb(uint32_t value) = 0;
        virtual bool get_measure_bandwidth_xdb(uint32_t &value) = 0;
        virtual bool set_measure_bandwidth_beta(uint32_t value) = 0;
        virtual bool get_measure_bandwidth_beta(uint32_t &value) = 0;
        virtual bool set_measure_demodulation(Demodulation value) = 0;
        virtual bool get_measure_demodulation(Demodulation &value) = 0;

      public:
        /**
         * @brief direction finding control
         */
        virtual bool set_measure_dfind_mode(DFindMode value) = 0;
        virtual bool get_measure_dfind_mode(DFindMode &value) = 0;
        virtual bool set_measure_dfind_average_time(uint32_t value) = 0; // unit: ms
        virtual bool get_measure_dfind_average_time(uint32_t &value) = 0;
        virtual bool set_measure_dfind_level_threshold(int32_t value) = 0; // unit: dBuV
        virtual bool get_measure_dfind_level_threshold(int32_t &value) = 0;
        virtual bool set_measure_dfind_quality_threshold(int32_t value) = 0; // unit: 1%
        virtual bool get_measure_dfind_quality_threshold(int32_t &value) = 0;
        virtual bool set_measure_dfind_bandwidth(uint64_t value) = 0; // unit: Hz, only available for one single signal
        virtual bool get_measure_dfind_bandwidth(uint64_t &value) = 0;
        virtual bool set_measure_dfind_rbw(uint64_t value) = 0; // unit: Hz, available for signals in wide band.
        virtual bool get_measure_dfind_rbw(uint64_t &value) = 0;
        virtual bool set_measure_dfind_spectrum_output(uint32_t value) = 0;
        virtual bool get_measure_dfind_spectrum_output(uint32_t &value) = 0;

      public:
        /**
         * @brief signal detection control
         *
         */
        virtual bool set_measure_signal(bool value) = 0;
        virtual bool get_measure_signal(bool &value) = 0;
        virtual bool set_measure_signal_threshold(int32_t value) = 0;
        virtual bool get_measure_signal_threshold(int32_t &value) = 0;
        virtual bool set_measure_signal_threshold_auto(bool value) = 0;
        virtual bool get_measure_signal_threshold_auto(bool &value) = 0;
        virtual bool set_measure_signal_threshold_tolerance(int32_t value) = 0;
        virtual bool get_measure_signal_threshold_tolerance(int32_t &value) = 0;
        virtual bool set_measure_signal_bandwidth_concatenation(uint64_t value) = 0; // unit: Hz
        virtual bool get_measure_signal_bandwidth_concatenation(uint64_t &value) = 0;
        virtual bool set_measure_signal_bandwidth_minimum(uint64_t value) = 0; // unit: Hz
        virtual bool get_measure_signal_bandwidth_minimum(uint64_t &value) = 0;
        virtual bool set_measure_signal_bandwidth_maximum(uint64_t value) = 0; // unit: Hz
        virtual bool get_measure_signal_bandwidth_maximum(uint64_t &value) = 0;

      public:
        /**
         * @brief scan control
         */
        virtual bool set_start_frequency(uint64_t value) = 0; // unit: Hz
        virtual bool get_start_frequency(uint64_t &value) = 0;
        virtual bool set_stop_frequency(uint64_t value) = 0; // unit: Hz
        virtual bool get_stop_frequency(uint64_t &value) = 0;
        virtual bool set_step_frequency(uint64_t value) = 0; // unit: Hz
        virtual bool get_step_frequency(uint64_t &value) = 0;

      public:
        /**
         * @brief mscan control
         */
        virtual bool set_mscan_count(uint32_t value) = 0;
        virtual bool get_mscan_count(uint32_t &value) = 0;
        virtual bool set_mscan_content(uint32_t index, const MScanControlParameter &value) = 0;
        virtual bool get_mscan_content(uint32_t index, const MScanControlParameter *&value) = 0;

        /**
         * @brief mpscan control
         */
        virtual bool set_mpscan_count(uint32_t value) = 0;
        virtual bool get_mpscan_count(uint32_t &value) = 0;
        virtual bool set_mpscan_content(uint32_t index, const ScanControlParameter &value) = 0;
        virtual bool get_mpscan_content(uint32_t index, const ScanControlParameter *&value) = 0;

      public:
        /**
         * @brief //ddc control
         */
        virtual bool set_ddc_count(uint32_t value) = 0;
        virtual bool get_ddc_count(uint32_t &value) = 0;
        virtual bool set_ddc_content(uint32_t index, const DDCControlParameter &value) = 0;
        virtual bool get_ddc_content(uint32_t index, const DDCControlParameter *&value) = 0;

      public:
        /**
         * @brief antenna control
         */
        virtual bool add_antenna(const AntennaInfo &antenna_info) = 0;
        virtual bool remove_antenna(const std::string &antenna_id) = 0;
        // virtual bool remove_antenna(const std::string &antenna_name) = 0;
        virtual bool get_antenna_id(std::vector<std::string> &value) = 0;
        virtual bool get_antenna_info(const std::string &antenna_id, AntennaInfo *&value) = 0;
        // virtual bool get_antenna_info(const std::string &antenna_name, struct AntennaInfo *&value) = 0;
        virtual bool select_antenna(const std::string &antenna_id) = 0;
        virtual bool get_selected_antenna(std::string &antenna_id, std::string &antenna_name) = 0;
        // virtual bool select_antenna(const std::string &antenna_name) = 0;
        virtual bool set_aac(bool value) = 0;
        virtual bool get_aac(bool &value) = 0;
        virtual bool set_polarization(Polarization value) = 0;
        virtual bool get_polarization(Polarization &value) = 0;

      public:
        /**
         * @brief calibration control
         */
        virtual bool set_level_calibration(bool value) = 0;
        virtual bool get_level_calibration(bool &value) = 0;
        virtual bool set_value_of_level_calibration(int16_t value) = 0;
        virtual bool get_value_of_level_calibration(int16_t &value) = 0;
        virtual bool set_spectrum_calibration(bool value) = 0;
        virtual bool get_spectrum_calibration(bool &value) = 0;
        virtual bool set_dfind_character_calibration(bool value) = 0;
        virtual bool get_dfind_character_calibration(bool &value) = 0;
        virtual bool set_angle_of_dfind_calibration(int16_t value) = 0;
        virtual bool get_angle_of_dfind_calibration(int16_t &value) = 0;
        virtual bool set_channel_calibrations(bool value) = 0;
        virtual bool get_channel_calibrations(bool &value) = 0;

      public:
        /**
         * @brief device
         */
        virtual bool set_device_gps_enable(bool value) = 0;
        virtual bool get_device_gps_enable(bool &value) = 0;
        virtual bool set_device_compass_enable(bool value) = 0;
        virtual bool get_device_compass_enable(bool &value) = 0;
        virtual bool set_device_power_enable(bool value) = 0;
        virtual bool get_device_power_enable(bool &value) = 0;
    };
}

#endif