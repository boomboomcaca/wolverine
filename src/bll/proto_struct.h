/**
 * @file proto_struct.h
 * @author Chen Peng
 * @brief Structs for protocol data.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef BLL_PROTO_STRUCT_H__
#define BLL_PROTO_STRUCT_H__

#include "common_enum.h"
#include "proto_enum.h"
#include <cstdint>

#pragma pack(push, 1)

namespace bll {
    typedef struct {
        uint32_t version;
        uint32_t data_count;
        uint8_t data_collection[0];
    } RawPacket, RawDataHeader, *PTRRawDataHeader;

    typedef struct {
        uint32_t tag; // mediadata enumerable type
        uint32_t version;
        uint32_t timestamp_seconds;
        uint32_t timestamp_nanoseconds;
        uint16_t ddc_count;
        uint16_t ddc_index;
        uint32_t size;   // total size of the object including size of memebers above
        uint8_t data[0]; // a specific object below, such as an object of RawIQ, RawLevel, RawDFind etc.
    } RawData, *PTRRawData;

    typedef struct {
        uint64_t frequency;         // unit: Hz
        uint64_t bandwidth;         // unit: Hz
        uint64_t sampling_rate;     // unit: Hz
        int32_t attenuation;        // unit: dB
        uint32_t data_count;        // the count of the I/Q pairs, that means it's half the size of data_collection.
        int16_t data_collection[0]; // I/Q data array, index starts with zero, and I datas take the even number sequences, while Q datas the odd.
    } RawIQ, *PTRRawIQ;

    typedef struct {
        uint64_t frequency;
        uint64_t bandwidth;
        int32_t attenuation;
        int16_t data;   // unit: 0.1 dBuV
        int16_t factor; // antenna factor
    } RawLevel, *PTRRawLevel;

    typedef struct {
        uint64_t frequency;
        uint64_t bandwidth;
        int32_t attenuation;
        uint32_t data_count;
        int16_t data_collection[0]; // spectrum data array, unit: 0.1 dBuV
    } RawSpectrum, *PTRRawSpectrum;

    typedef struct {
        AudioFormat audio_format;
        uint64_t sampling_rate;
        uint32_t channel_count;
        uint32_t bytes_per_second;
        uint32_t block_align;
        uint32_t bits_per_sample;
        uint32_t data_count;
        uint8_t data_collection[0];
    } RawAudio, *PTRRawAudio;

    typedef struct {
        uint64_t frequency;
        uint64_t xdb;  //  unit: dB
        uint64_t beta; // unit: %
        float depth_deviation;
        float positive_depth_deviation;
        float negative_depth_deviation;
    } RawITU, *PTRRawITU;

    typedef struct {
        uint32_t segment_index;
        uint64_t start_frequency; // unit: Hz
        uint64_t stop_frequency;  // unit: Hz
        uint64_t step_frequency;  // unit: Hz
        uint32_t total_count;
        uint32_t offset;
        uint32_t data_count;
        uint32_t signal_count;
        int16_t data_collection[0]; // scan/spectrum data array, unit: 0.1 dBuV.
        /**
         * @brief
         * here it expects after data_collection:
         * a following 4-size uint32-based signal index pair array indicating the start and stop index of each signal
         */
    } RawScan, *PTRRawScan;

    typedef struct {
        uint32_t timestamp_seconds;
        uint32_t timestamp_nanoseconds;
        uint64_t frequency;
        uint64_t bandwidth;
        uint64_t sampling_rate;
        int32_t attenuation;
        uint32_t data_count;        // similar to RawIQ
        int16_t data_collection[0]; // similar to RawIQ
    } RawTDOA, *PTRRawTDOA;

    typedef struct {
        uint64_t frequency;
        uint64_t bandwidth;
        int16_t level;   // unit: 0.1 dBuV
        int16_t azimuth; // unit: 0.1 deg
        int16_t quality; // unit: 0.1%
        CCIMethod cci_method;
        uint32_t extra_size; // plus the size (4 bytes) of itself
        /**
         * here it expects:
         * a 2-size uint16-based field indicating whether there is a transform for amplitude/phase or not, 0 - no, 1 - yes
         * a 2-size uint16-based field indicating the length of dfind group characterizing the raw character array
         * a 2-size uint16-based field indicating the length of character array either for actually received data or for generated or pre-received samples
         * a 2-size uini16-based field indicating the length of angles characterizing the correlations
         * a 4-size float-based raw character array
         * a 4-size float-based actual received and processed character array
         * a 4-size float-based generated or pre-received and processed character array
         * a 2-size int16-based correlation array with a length of angle counts
         */
        uint8_t extra_data[0];
    } RawDFind, *PTRRawDFind;

    typedef struct {
        uint64_t frequency;
        uint64_t bandwidth;
        CCIMethod cci_method;
        uint32_t data_count; // the count of level, azimuth and quality pairs
        uint32_t signal_count;
        /**
         * here it expects:
         * a following 2-size int16-based level array with unit of 0.1 dBuV
         * a following 2-size int16-based azimuth array
         * a following 2-size int16-based quality array with unit of 0.1%
         * a following 4-size uint32-based signal index pair array indicating the start and stop index of each signal
         * @remarks
         * 1. rbw of the spectra could be inferred from the result by the following formula: rbw = bandwidth / data_count
         * 2. the center frequency of each signal could be inferred from the result by the following formula: center_frequency = (frequency - bandwidth / 2) + rbw * (start_index + stop_index) / 2
         */
        uint8_t data_collection[0];
    } RawDFPan, *PTRRawDFPan;

    typedef struct {
        uint32_t segment_index;
        uint64_t start_frequency;
        uint64_t stop_frequency;
        uint64_t step_frequency;
        uint32_t total_count;
        uint32_t offset;
        uint32_t data_count;
        uint32_t signal_count;
        /**
         * @remarks
         * similar to RawDFPan,
         * while step_frequency is actually the rbw of the whole frequency band,
         * and the center frequency of each signal is calculated by the following formula: center_frequency = start_frequency + step_frequency * (offset + (start_index + stop_index) / 2)
         */
        uint8_t data_collection[0];
    } RawDFScan, *PTRRawDFScan;

    typedef struct {
        uint64_t frequency;
        uint64_t bandwidth;
        uint16_t signal_count;
        uint32_t data_count;
        int16_t data_collection[0]; // unit: 0.1%
    } RawSSE, *PTRRawSSE;

    typedef struct {
        uint32_t timestamp_seconds;     // second partial of timestamp
        uint32_t timestamp_nanoseconds; // nanosecond partial of timestamp
        int32_t altitude;               // unit: 0.1 m
        int32_t latitude;               // unit: 0.000001 deg, positive for N and negative for S
        int32_t longitude;              // unit: 0.000001 deg, positive for E and negative for W
        int32_t speed;                  // unit: 0.001 m
        int32_t heading;                // unit: 0.01 deg
        uint16_t satellites;            // number of satellites;
        uint8_t status;                 // none zero means valid, otherwise invalid
    } GPS, *PTRGPS;

    typedef struct {
        int32_t heading; // unit: 0.1 deg
        int32_t pitch;   // unit: 0.1 deg
        int32_t rolling; // unit: 0.1 deg
    } Compass, *PTRCompass;

    typedef struct {
        uint8_t plugged_in;             // 0 - not plugged in, 1 - plugged in
        uint8_t battery_installed;      // 0 - not installed, 1 - installed
        uint8_t battery_health;         // 0 - bad, 1 - good
        int32_t battery_percentage;     // 0 - 1000, unit: 0.1%, less than 0 means invalid
        int32_t battery_remaining_time; // unit: min, less than 0 means invalid
        int32_t battery_voltage;        // unit: mV, less than 0 means invalid
        int32_t battery_current;        // unit: mA, less than 0 means invalid
        int32_t battery_temperature;    // unit: 0.1 degree celcius, less than 0 means invalid
    } Power, *PTRPower;
}

#pragma pack(pop)

#endif