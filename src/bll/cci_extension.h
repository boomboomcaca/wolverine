/**
 * @file cci_extension.h
 * @author Chen Peng
 * @brief Cross-correlation interferometry extension class used to handle direction finding according to antenna configuration.
 * And also provide interface to handle experimental direction finding data.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef BLL_CCI_EXTENSION_H__
#define BLL_CCI_EXTENSION_H__

#include "common_enum.h"
#include <cstdint>
#include <string>
#include <unordered_map>

namespace bll {
    class CCIExtension {
      public:
        CCIExtension();
        virtual ~CCIExtension();

      public:
        virtual bool get_antenna_aperture(float &value) = 0;
        virtual bool get_antenna_angle_offset_zero(float &value) = 0;
        virtual bool get_antenna_input_channel_count(uint32_t &value) = 0;
        virtual bool get_antenna_array_element_count(uint32_t &value) = 0;

      public:
        virtual bool get_dfind_group_count(uint32_t &value) = 0;
        virtual bool get_dfind_frequency_step(uint64_t &value) = 0;
        virtual bool get_dfind_h_angle_step(uint32_t &value) = 0;
        virtual bool get_dfind_h_angle_count(uint32_t &value) = 0;
        virtual bool get_dfind_v_angle_step(uint32_t &value) = 0;
        virtual bool get_dfind_v_angle_count(uint32_t &value) = 0;
        virtual bool get_dfind_baseline(DFindBaseline &value) = 0;

      public:
        virtual bool get_character_count_per_angle_per_frequency(uint32_t &value) = 0;
        virtual bool read_character(uint64_t frequency, float *character, uint32_t character_length, uint32_t &read_character_length, bool theoretical_dfind) = 0;
        virtual bool write_character(uint64_t frequency, uint32_t h_angle, uint32_t v_angle, const float *character, uint32_t character_length, uint32_t &written_character_length) = 0;
        virtual bool flush_character() = 0;
    };
}

#endif