/**
 * @file sse_extension.h
 * @author Chen Peng
 * @brief Spatial Spectrum Evaluation (SSE) class used to handle phase difference calibration between channels.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef BLL_SSE_EXTENSION_H__
#define BLL_SSE_EXTENSION_H__

#include <cstdint>
#include <set>

namespace bll {
    class SSExtension {
      public:
        SSExtension(uint64_t minimum_frequency, uint64_t maximum_frequency, uint32_t input_channel_count);
        virtual ~SSExtension();

      public:
        SSExtension(const SSExtension &extension);
        SSExtension(SSExtension &&extension);
        SSExtension &operator=(const SSExtension &extension);
        SSExtension &operator=(SSExtension &&extension);

      public:
        virtual bool read_sse_calibration(uint64_t frequency, float *calibration, uint32_t calibration_length, uint32_t &read_calibration_length);
        virtual bool write_sse_calibration(uint64_t frequency, const float *calibration, uint32_t calibration_legnth, uint32_t &written_calibration_length);
        virtual bool flush_sse_calibration();

      protected:
        std::set<uint64_t> __sse_frequency_calibration_hit_set;
        uint8_t *__sse_calibration_buffer;
        uint64_t __sse_calibration_buffer_size;
        uint64_t __minimum_frequency;
        uint64_t __maximum_frequency;
        uint32_t __input_channel_count;
    };
}

#endif