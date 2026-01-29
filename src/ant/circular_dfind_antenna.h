/**
 * @file circular_dfind_antenna.h
 * @author Chen Peng
 * @brief Direction finding antenna implementations derived from Antenna, CCIExtension and SSExtension classes.
 * @remarks In general, almost all circular direction finding antennas are supporting CCI (Cross Correlation Interferometry) direction finding even if they have only 1 RF channel.
 * But, not all of them are supporting SSE (Spatial Spectrum Estimation) direction finding, for example, the circular direction finding antenna with less than 3 RF channels.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef ANT_CIRCULAR_DFIND_ANTENNA_H__
#define ANT_CIRCULAR_DFIND_ANTENNA_H__

#include "antenna.h"
#include "bll/cci_extension.h"
#include <set>

namespace ant {
    class CircularDFindAntenna : public Antenna, public CCIExtension {
      public:
        CircularDFindAntenna(const AntennaInfo &antenna_info);
        virtual ~CircularDFindAntenna();

      public:
        CircularDFindAntenna(const CircularDFindAntenna &antenna);
        CircularDFindAntenna(CircularDFindAntenna &&antenna);
        CircularDFindAntenna &operator=(const CircularDFindAntenna &antenna);
        CircularDFindAntenna &operator=(CircularDFindAntenna &&antenna);

      public:
        bool get_antenna_aperture(float &value) override;
        bool get_antenna_angle_offset_zero(float &value) override;
        bool get_antenna_input_channel_count(uint32_t &value) override;
        bool get_antenna_array_element_count(uint32_t &value) override;

      public:
        bool get_dfind_group_count(uint32_t &value) override;
        bool get_dfind_frequency_step(uint64_t &value) override;
        bool get_dfind_h_angle_step(uint32_t &value) override;
        bool get_dfind_h_angle_count(uint32_t &value) override;
        bool get_dfind_v_angle_step(uint32_t &value) override;
        bool get_dfind_v_angle_count(uint32_t &value) override;
        bool get_dfind_baseline(DFindBaseline &dfind_baseline) override;

      public:
        bool switch_on(const SwitchExtension &switch_extension) override;
        bool switch_off(const SwitchExtension &switch_extension) override;

      public:
        bool get_character_count_per_angle_per_frequency(uint32_t &value) override;
        bool read_character(uint64_t frequency, float *character, uint32_t character_length, uint32_t &read_character_length, bool theoretical_dfind = false) override;
        bool write_character(uint64_t frequency, uint32_t h_angle, uint32_t v_angle, const float *character, uint32_t character_length, uint32_t &written_character_length) override;
        bool flush_character() override;

      private:
        std::set<uint64_t> __cci_frequency_omni_character_hit_set;
        uint8_t *__cci_character_buffer;
        uint64_t __cci_character_buffer_size;
        uint8_t *__cci_theroetical_character_buffer;
        uint64_t __cci_theroetical_character_buffer_size;
    };
}

#endif