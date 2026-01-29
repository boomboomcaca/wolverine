/**
 * @file configurator.h
 * @author Chen Peng
 * @brief Configurator class to load and save configuration file. And also provide interface to get and set configuration.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CFG_CONFIGURATOR_H__
#define CFG_CONFIGURATOR_H__

#include "bll/common_enum.h"
#include "bll/common_struct.h"
#include "nlohmann/json.hpp"
#include <string>
#include <vector>

using namespace bll;

namespace cfg {
    class Configurator {
      public:
        virtual ~Configurator();

      public:
        static Configurator &get_instance();

      public:
        bool load(const std::string &file_path);
        bool save(const std::string &file_path);

      public:
        uint32_t get_control_port() const;
        std::string get_radio_frequency_model() const;
        uint32_t get_channel_count() const;
        bool get_theoretical_direction_finding() const;
        const std::vector<AccessoryInfo> &get_accessories() const;
        uint32_t get_stablization_period() const;
        float get_frequency_offset_ratio() const;
        float get_invalid_data_percentage() const;
        const std::vector<float> &get_level_corrections() const;
        std::string get_antenna_info_file() const;
        std::string get_config_literals() const;

      public:
        void set_control_port(uint32_t value);
        void set_radio_frequency_model(const std::string &value);
        void set_channel_count(uint32_t value);
        void set_theoretical_direction_finding(bool value);
        void set_stablization_period(uint32_t value);
        void set_frequency_offset_ratio(float value);
        void set_invalid_data_percentage(float value);
        void set_antenna_info_file(const std::string &value);

      private:
        Configurator();
        Configurator(const Configurator &) = delete;
        Configurator &operator=(const Configurator &) = delete;

      private:
        Configuration __configuration;
    };
}

#endif
