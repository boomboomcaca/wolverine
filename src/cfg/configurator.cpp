#include "configurator.h"
#include <fstream>

namespace cfg {
    Configurator::Configurator()
        : __configuration({
              5025,                         // control port
              std::string{"tsrl608a1"},     // radio frequency model
              1,                            // channel count
              false,                        // theoretical direction finding
              std::vector<AccessoryInfo>(), // accessories
              0,                            // stablization period
              0,                            // frequency offset ratio
              0,                            // invalid data percentage
              std::vector<float>(26, 0),    // level corrections
              std::string{"antenna.json"}   // antenna info file
          }) {}

    Configurator::~Configurator() {}

    Configurator &Configurator::get_instance() {
        static Configurator instance;
        return instance;
    }

    bool Configurator::load(const std::string &file_path) {
        std::ifstream in_file(file_path);
        if (!in_file.is_open()) {
            return false;
        }
        nlohmann::json j;
        in_file >> j;
        from_json(j, __configuration);
        in_file.close();

        return true;
    }

    bool Configurator::save(const std::string &file_path) {
        std::ofstream out_file(file_path);
        if (!out_file.is_open()) {
            return false;
        }
        nlohmann::ordered_json j = nlohmann::ordered_json(__configuration);
        out_file << j.dump(4);
        out_file.close();

        return true;
    }

    uint32_t Configurator::get_control_port() const {
        return __configuration.control_port;
    }

    std::string Configurator::get_radio_frequency_model() const {
        return __configuration.radio_frequency_model;
    }

    uint32_t Configurator::get_channel_count() const {
        return __configuration.channel_count;
    }

    bool Configurator::get_theoretical_direction_finding() const {
        return __configuration.theoretical_direction_finding;
    }

    const std::vector<AccessoryInfo> &Configurator::get_accessories() const {
        return __configuration.accessories;
    }

    uint32_t Configurator::get_stablization_period() const {
        return __configuration.stablization_period;
    }

    float Configurator::get_frequency_offset_ratio() const {
        return __configuration.frequency_offset_ratio;
    }

    float Configurator::get_invalid_data_percentage() const {
        return __configuration.invalid_data_percentage;
    }

    const std::vector<float> &Configurator::get_level_corrections() const {
        return __configuration.level_corrections;
    }

    std::string Configurator::get_antenna_info_file() const {
        return __configuration.antenna_info_file;
    }

    std::string Configurator::get_config_literals() const {
        return nlohmann::ordered_json(__configuration).dump(4);
    }

    void Configurator::set_control_port(uint32_t value) {
        __configuration.control_port = value;
    }

    void Configurator::set_radio_frequency_model(const std::string &value) {
        __configuration.radio_frequency_model = value;
    }

    void Configurator::set_channel_count(uint32_t value) {
        __configuration.channel_count = value;
    }

    void Configurator::set_theoretical_direction_finding(bool value) {
        __configuration.theoretical_direction_finding = value;
    }

    void Configurator::set_stablization_period(uint32_t value) {
        __configuration.stablization_period = value;
    }

    void Configurator::set_frequency_offset_ratio(float value) {
        __configuration.frequency_offset_ratio = value;
    }

    void Configurator::set_invalid_data_percentage(float value) {
        __configuration.invalid_data_percentage = value;
    }

    void Configurator::set_antenna_info_file(const std::string &value) {
        __configuration.antenna_info_file = value;
    }
}