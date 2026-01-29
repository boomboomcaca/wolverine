/**
 * @file antenna.h
 * @author Chen Peng
 * @brief Abstract antenna class providing basic antenna configuration, antenna switch and antenna factor interfaces.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef ANT_ANTENNA_H__
#define ANT_ANTENNA_H__

#include "bll/common_struct.h"
#include "bll/switch_extension.h"
#include <string>

using namespace bll;

namespace ant {
    class Antenna {
      public:
        Antenna();
        virtual ~Antenna();

      public:
        bool get_antenna_id(std::string &id) const;
        bool get_antenna_name(std::string &name) const;
        bool get_antenna_type(AntennaType &antenna_type) const;
        bool get_antenna_polarization(Polarization &polarization) const;
        bool get_antenna_info(AntennaInfo *&antenna_info) const;
        bool frequency_in_range(uint64_t frequency) const;

      public:
        virtual bool switch_on(const SwitchExtension &switch_extension) = 0;
        virtual bool switch_off(const SwitchExtension &switch_extension) = 0;

      public:
        virtual bool get_antenna_factor(int16_t *factor, uint32_t factor_length, uint64_t start_frequency, uint64_t step_frequency);
        virtual bool get_antenna_factor(int16_t *factor, uint64_t *frequencies, uint32_t frequency_factor_length);

      protected:
        std::unique_ptr<AntennaInfo> __antenna_info;
    };
}

#endif