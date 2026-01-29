/**
 * @file common_struct.h
 * @author Chen Peng
 * @brief Structs types for general use.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef BLL_COMMON_STRUCT_H__
#define BLL_COMMON_STRUCT_H__

#include "common_enum.h"
#include "common_macro.h"
#include "misc/utils.h"
#include "nlohmann/json.hpp"
#include "proto_enum.h"
#include <cstdint>
#include <string>
#include <vector>

namespace bll {
    typedef struct {
        uint64_t bandwidth;
        uint64_t sampling_rate;
        float invalid_data_ratio;
        uint64_t buffer_size;
    } BandwidthControlInformation;

    typedef struct {
        uint64_t minimum_frequency;
        uint64_t maximum_frequency;
        uint64_t frequency_resolution;
        int32_t minimum_attenuation;
        int32_t maximum_attenuation;
        int32_t rf_attenuation_resolution;
        int32_t if_attenuation_resolution;
        uint64_t narrow_bandwidth;
        uint64_t wide_bandwidth;
        uint32_t bandwidth_count;
        BandwidthControlInformation bandwidth_control_info[MAX_BANDWIDTH_COUNT];
    } RadioControlInformation;

    inline void to_json(nlohmann::ordered_json &json_, const RadioControlInformation &radio_control_info) {
        json_["minimum_frequency"] = radio_control_info.minimum_frequency;
        json_["maximum_frequency"] = radio_control_info.maximum_frequency;
        json_["frequency_resolution"] = radio_control_info.frequency_resolution;
        json_["minimum_attenuation"] = radio_control_info.minimum_attenuation;
        json_["maximum_attenuation"] = radio_control_info.maximum_attenuation;
        json_["rf_attenuation_resolution"] = radio_control_info.rf_attenuation_resolution;
        json_["if_attenuation_resolution"] = radio_control_info.if_attenuation_resolution;
        json_["narrow_bandwidth"] = radio_control_info.narrow_bandwidth;
        json_["wide_bandwidth"] = radio_control_info.wide_bandwidth;
        json_["bandwidth_count"] = radio_control_info.bandwidth_count;
        std::vector<uint64_t> bandwidths;
        for (uint32_t index = 0; index < radio_control_info.bandwidth_count; ++index) {
            bandwidths.push_back(radio_control_info.bandwidth_control_info[index].bandwidth);
        }
        json_["bandwidths"] = bandwidths;
    }

    typedef struct {
        bool enabled;
        uint64_t frequency;
        uint64_t bandwidth;
        Demodulation demodulation;
    } DiscreteSignalControlParameter, MScanControlParameter, DDCControlParameter;

    typedef struct {
        uint64_t start_frequency;
        uint64_t stop_frequency;
        uint64_t step_frequency;
    } FrequencyBandControlParameter, ScanControlParameter;

    typedef struct {
        std::string id;
        std::string name;
        AntennaType antenna_type;
        Polarization polarization;
        uint64_t minimum_frequency;
        uint64_t maximum_frequency;
    } AntennaInfo;

    typedef struct MonitoringAntennaInfo : public AntennaInfo {
        AntennaMode antenna_mode;
        uint16_t port_number;
        int16_t off_code;
        int16_t passive_code;
        int16_t active_code;
    } MonoMonitoringAntennaInfo;

    typedef struct DFindAntennaInfo : public AntennaInfo {
        float aperture;
        float angle_offset_zero;
        uint32_t input_channel_count;
        uint32_t antenna_array_element_count;
        uint64_t calibration_frequency_step;
        uint32_t calibration_h_angle_step;
        uint32_t calibration_v_angle_step;
        DFindBaseline dfind_baseline;
        int16_t off_code;
        std::vector<int16_t> on_code;
    } CircularDFindAntennaInfo;

    inline void to_json(nlohmann::ordered_json &json_, const AntennaInfo &antenna_info) {
        json_ = nlohmann::ordered_json{
            {"id", antenna_info.id},
            {"name", antenna_info.name},
            {"antenna_type", static_cast<int32_t>(antenna_info.antenna_type)},
            {"polarization", static_cast<int32_t>(antenna_info.polarization)},
            {"minimum_frequency", antenna_info.minimum_frequency},
            {"maximum_frequency", antenna_info.maximum_frequency}};
        if (antenna_info.antenna_type == AntennaType::Monitoring) {
            auto monitoring_antenna_info = static_cast<const MonitoringAntennaInfo &>(antenna_info);
            json_["antenna_mode"] = static_cast<int32_t>(monitoring_antenna_info.antenna_mode);
            json_["port_number"] = monitoring_antenna_info.port_number;
            json_["off_code"] = monitoring_antenna_info.off_code;
            json_["passive_code"] = monitoring_antenna_info.passive_code;
            json_["active_code"] = monitoring_antenna_info.active_code;
        } else if (antenna_info.antenna_type == AntennaType::DirectionFinding) {
            auto direction_finding_antenna_info = static_cast<const CircularDFindAntennaInfo &>(antenna_info);
            json_["aperture"] = direction_finding_antenna_info.aperture;
            json_["angle_offset_zero"] = direction_finding_antenna_info.angle_offset_zero;
            json_["input_channel_count"] = direction_finding_antenna_info.input_channel_count;
            json_["antenna_array_element_count"] = direction_finding_antenna_info.antenna_array_element_count;
            json_["calibration_frequency_step"] = direction_finding_antenna_info.calibration_frequency_step;
            json_["calibration_h_angle_step"] = direction_finding_antenna_info.calibration_h_angle_step;
            json_["calibration_v_angle_step"] = direction_finding_antenna_info.calibration_v_angle_step;
            json_["dfind_baseline"] = static_cast<int32_t>(direction_finding_antenna_info.dfind_baseline);
            json_["off_code"] = direction_finding_antenna_info.off_code;
            json_["on_code"] = direction_finding_antenna_info.on_code;
        }
    }

    inline void to_json(nlohmann::json &json_, const AntennaInfo &antenna_info) {
        json_ = nlohmann::json{
            {"id", antenna_info.id},
            {"name", antenna_info.name},
            {"antenna_type", static_cast<int32_t>(antenna_info.antenna_type)},
            {"polarization", static_cast<int32_t>(antenna_info.polarization)},
            {"minimum_frequency", antenna_info.minimum_frequency},
            {"maximum_frequency", antenna_info.maximum_frequency}};
        if (antenna_info.antenna_type == AntennaType::Monitoring) {
            auto monitoring_antenna_info = static_cast<const MonitoringAntennaInfo &>(antenna_info);
            json_["antenna_mode"] = static_cast<int32_t>(monitoring_antenna_info.antenna_mode);
            json_["port_number"] = monitoring_antenna_info.port_number;
            json_["off_code"] = monitoring_antenna_info.off_code;
            json_["passive_code"] = monitoring_antenna_info.passive_code;
            json_["active_code"] = monitoring_antenna_info.active_code;
        } else if (antenna_info.antenna_type == AntennaType::DirectionFinding) {
            auto direction_finding_antenna_info = static_cast<const CircularDFindAntennaInfo &>(antenna_info);
            json_["aperture"] = direction_finding_antenna_info.aperture;
            json_["angle_offset_zero"] = direction_finding_antenna_info.angle_offset_zero;
            json_["input_channel_count"] = direction_finding_antenna_info.input_channel_count;
            json_["antenna_array_element_count"] = direction_finding_antenna_info.antenna_array_element_count;
            json_["calibration_frequency_step"] = direction_finding_antenna_info.calibration_frequency_step;
            json_["calibration_h_angle_step"] = direction_finding_antenna_info.calibration_h_angle_step;
            json_["calibration_v_angle_step"] = direction_finding_antenna_info.calibration_v_angle_step;
            json_["dfind_baseline"] = static_cast<int32_t>(direction_finding_antenna_info.dfind_baseline);
            json_["off_code"] = direction_finding_antenna_info.off_code;
            json_["on_code"] = direction_finding_antenna_info.on_code;
        }
    }

    inline void from_json(const nlohmann::json &json_, AntennaInfo &antenna_info) {
        if (json_.contains("id")) {
            json_.at("id").get_to(antenna_info.id);
        } else {
            antenna_info.id = misc::generate_uuid();
        }
        if (json_.contains("name")) {
            json_.at("name").get_to(antenna_info.name);
        }
        if (json_.contains("antenna_type")) {
            json_.at("antenna_type").get_to(antenna_info.antenna_type);
        }
        if (json_.contains("polarization")) {
            json_.at("polarization").get_to(antenna_info.polarization);
        }
        if (json_.contains("minimum_frequency")) {
            json_.at("minimum_frequency").get_to(antenna_info.minimum_frequency);
        }
        if (json_.contains("maximum_frequency")) {
            json_.at("maximum_frequency").get_to(antenna_info.maximum_frequency);
        }
        if (antenna_info.antenna_type == AntennaType::Monitoring) {
            auto &monitoring_antenna_info = static_cast<MonitoringAntennaInfo &>(antenna_info);
            if (json_.contains("antenna_mode")) {
                json_.at("antenna_mode").get_to(monitoring_antenna_info.antenna_mode);
            }
            if (json_.contains("port_number")) {
                json_.at("port_number").get_to(monitoring_antenna_info.port_number);
            }
            if (json_.contains("off_code")) {
                json_.at("off_code").get_to(monitoring_antenna_info.off_code);
            }
            if (json_.contains("passive_code")) {
                json_.at("passive_code").get_to(monitoring_antenna_info.passive_code);
            }
            if (json_.contains("active_code")) {
                json_.at("active_code").get_to(monitoring_antenna_info.active_code);
            }
        } else if (antenna_info.antenna_type == AntennaType::DirectionFinding) {
            auto &direction_finding_antenna_info = static_cast<DFindAntennaInfo &>(antenna_info);
            if (json_.contains("aperture")) {
                json_.at("aperture").get_to(direction_finding_antenna_info.aperture);
            }
            if (json_.contains("angle_offset_zero")) {
                json_.at("angle_offset_zero").get_to(direction_finding_antenna_info.angle_offset_zero);
            }
            if (json_.contains("input_channel_count")) {
                json_.at("input_channel_count").get_to(direction_finding_antenna_info.input_channel_count);
            }
            if (json_.contains("antenna_array_element_count")) {
                json_.at("antenna_array_element_count").get_to(direction_finding_antenna_info.antenna_array_element_count);
            }
            if (json_.contains("calibration_frequency_step")) {
                json_.at("calibration_frequency_step").get_to(direction_finding_antenna_info.calibration_frequency_step);
            }
            if (json_.contains("calibration_h_angle_step")) {
                json_.at("calibration_h_angle_step").get_to(direction_finding_antenna_info.calibration_h_angle_step);
            }
            if (json_.contains("calibration_v_angle_step")) {
                json_.at("calibration_v_angle_step").get_to(direction_finding_antenna_info.calibration_v_angle_step);
            } else {
                direction_finding_antenna_info.calibration_v_angle_step = 90;
            }
            if (json_.contains("dfind_baseline")) {
                json_.at("dfind_baseline").get_to(direction_finding_antenna_info.dfind_baseline);
            } else {
                direction_finding_antenna_info.dfind_baseline = DFindBaseline::Standard;
            }
            if (json_.contains("off_code")) {
                json_.at("off_code").get_to(direction_finding_antenna_info.off_code);
            }
            if (json_.contains("on_code")) {
                json_.at("on_code").get_to(direction_finding_antenna_info.on_code);
            }
        }
    }

    typedef struct {
        AccessoryType type;
        ConnectionType connection_type;
        std::string parameter;
    } AccessoryInfo;

    inline void to_json(nlohmann::ordered_json &json_, const AccessoryInfo &accessory_info) {
        json_ = nlohmann::ordered_json{
            {"type", static_cast<int32_t>(accessory_info.type)},
            {"connection_type", static_cast<int32_t>(accessory_info.connection_type)},
            {"parameter", accessory_info.parameter}};
    }

    inline void to_json(nlohmann::json &json_, const AccessoryInfo &accessory_info) {
        json_ = nlohmann::json{
            {"type", static_cast<int32_t>(accessory_info.type)},
            {"connection_type", static_cast<int32_t>(accessory_info.connection_type)},
            {"parameter", accessory_info.parameter}};
    }

    inline void from_json(const nlohmann::json &json_, AccessoryInfo &accessory_info) {
        if (json_.contains("type")) {
            json_.at("type").get_to(accessory_info.type);
        }
        if (json_.contains("connection_type")) {
            json_.at("connection_type").get_to(accessory_info.connection_type);
        }
        if (json_.contains("parameter")) {
            json_.at("parameter").get_to(accessory_info.parameter);
        }
    }

    typedef struct {
        uint32_t control_port;
        std::string radio_frequency_model;
        uint32_t channel_count;
        bool theoretical_direction_finding;
        std::vector<AccessoryInfo> accessories;
        uint32_t stablization_period;
        float frequency_offset_ratio;
        float invalid_data_percentage;
        std::vector<float> level_corrections;
        std::string antenna_info_file;
    } Configuration;

    inline void to_json(nlohmann::ordered_json &json_, const Configuration &configuration) {
        json_["control_port"] = configuration.control_port;
        json_["radio_frequency_model"] = configuration.radio_frequency_model;
        json_["channel_count"] = configuration.channel_count;
        json_["theoretical_direction_finding"] = configuration.theoretical_direction_finding;
        json_["accessories"] = configuration.accessories;
        json_["stablization_period"] = configuration.stablization_period;
        json_["frequency_offset_ratio"] = configuration.frequency_offset_ratio;
        json_["invalid_data_percentage"] = configuration.invalid_data_percentage;
        json_["level_corrections"] = configuration.level_corrections;
        json_["antenna_info_file"] = configuration.antenna_info_file;
    }

    inline void to_json(nlohmann::json &json_, const Configuration &configuration) {
        json_["control_port"] = configuration.control_port;
        json_["radio_frequency_model"] = configuration.radio_frequency_model;
        json_["channel_count"] = configuration.channel_count;
        json_["theoretical_direction_finding"] = configuration.theoretical_direction_finding;
        json_["accessories"] = configuration.accessories;
        json_["stablization_period"] = configuration.stablization_period;
        json_["frequency_offset_ratio"] = configuration.frequency_offset_ratio;
        json_["invalid_data_percentage"] = configuration.invalid_data_percentage;
        json_["level_corrections"] = configuration.level_corrections;
        json_["antenna_info_file"] = configuration.antenna_info_file;
    }

    inline void from_json(const nlohmann::json &json_, Configuration &configuration) {
        if (json_.contains("control_port")) {
            json_.at("control_port").get_to(configuration.control_port);
        }
        if (json_.contains("radio_frequency_model")) {
            json_.at("radio_frequency_model").get_to(configuration.radio_frequency_model);
        }
        if (json_.contains("channel_count")) {
            json_.at("channel_count").get_to(configuration.channel_count);
        }
        if (json_.contains("theoretical_direction_finding")) {
            json_.at("theoretical_direction_finding").get_to(configuration.theoretical_direction_finding);
        }
        if (json_.contains("accessories")) {
            json_.at("accessories").get_to(configuration.accessories);
        }
        if (json_.contains("stablization_period")) {
            json_.at("stablization_period").get_to(configuration.stablization_period);
        }
        if (json_.contains("frequency_offset_ratio")) {
            json_.at("frequency_offset_ratio").get_to(configuration.frequency_offset_ratio);
        }
        if (json_.contains("invalid_data_percentage")) {
            json_.at("invalid_data_percentage").get_to(configuration.invalid_data_percentage);
        }
        if (json_.contains("level_corrections")) {
            json_.at("level_corrections").get_to(configuration.level_corrections);
        }
        if (json_.contains("antenna_info_file")) {
            json_.at("antenna_info_file").get_to(configuration.antenna_info_file);
        }
    }
}

#endif