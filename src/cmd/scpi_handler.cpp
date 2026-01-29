#include "scpi_handler.h"
#include "ccc/stream_factory.h"
#include "iostream"
#include "misc/utils.h"
#include <algorithm>
#include <sstream>

using namespace misc;
using namespace ccc;
using namespace bll;

namespace cmd {
    // /**
    //  * @brief attach_port
    //  * @remarks [ALEPh:]TRANsmission:TCP <trans1[,trans2[...]]>
    //  */
    // bool set_transmission_tcp(ScpiExtension &scpi, const std::string &parameter) {
    //     return true;
    // }

    /**
     * @brief attach_port
     * @remarks [ALEPh:]TRANsmission:UDP <ip>,<port>,<trans1,[trans2[...]]>
     */
    bool set_transmission_udp(ScpiExtension &scpi, const std::string &parameter) {
        std::vector<std::string> parameters;
        split(parameters, parameter, ",");
        if (parameters.size() < 3) {
            return false;
        }

        if (parameters[0].length() < 3 || parameters[0][0] != '"' || parameters[0][parameters[0].length() - 1] != '"') {
            return false;
        }

        auto ip_address = parameters[0].substr(1, parameters[0].length() - 2); // ip address format : "xxx.xxx.xxx.xxx", including '"'
        auto port = std::stoi(parameters[1]);
        auto stream = StreamFactory::create_stream(StreamType::UdpClient, ip_address, port);
        if (stream == nullptr) {
            return false;
        }

        for (std::size_t index = 2; index < parameters.size(); ++index) {
            if (transmission_map.find(parameters[index]) == transmission_map.end()) {
                std::cerr << YELLOW << "Invalid transmission type: " << parameters[index] << RESET << std::endl;
                continue;
            }
            if (!scpi.attach_port(transmission_map.at(parameters[index]), std::move(stream))) {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief attach_port
     * @remarks [ALEPh:]TRANsmission:CLEar <trans1[,trans2[...]]>
     */
    bool set_transmission_clear(ScpiExtension &scpi, const std::string &parameter) {
        std::vector<std::string> parameters;
        split(parameters, parameter, ",");
        if (parameters.size() < 1) {
            for (auto transmission : transmission_map) {
                scpi.attach_port(transmission.second, nullptr);
            }
        }

        for (std::size_t index = 0; index < parameters.size(); ++index) {
            if (transmission_map.find(parameters[index]) == transmission_map.end()) {
                std::cerr << YELLOW << "Invalid transmission type: " << parameters[index] << RESET << std::endl;
                continue;
            }
            if (!scpi.attach_port(transmission_map.at(parameters[index]), nullptr)) {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief set_media
     * @remarks [ALEPh:]TRANsmission:MEDia <media1[,media2[...]]>
     */
    bool set_transmission_media(ScpiExtension &scpi, const std::string &parameter) {
        std::vector<std::string> parameters;
        split(parameters, parameter, ",");
        MediaType media_type = MediaType::None;
        for (std::size_t index = 0; index < parameters.size(); ++index) {
            if (media_type_map.find(parameters[index]) == media_type_map.end()) {
                std::cerr << YELLOW << "Invalid media type: " << parameters[index] << RESET << std::endl;
                continue;
            }
            media_type |= media_type_map.at(parameters[index]);
        }
        return scpi.set_media(media_type);
    }

    /**
     * @brief get_system_info
     * @remarks [ALEPh:]SYSTem:INFormation?
     */
    bool get_system_info(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        if (!scpi.get_system_info(value)) {
            return false;
        }
        value = '"' + value + '"';
        return true;
    }

    /**
     * @brief get_system_version
     * @remarks [ALEPh:]SYSTem:VERSion?
     */
    bool get_system_version(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        if (!scpi.get_system_version(value)) {
            return false;
        }
        value = '"' + value + '"';
        return true;
    }

    /**
     * @brief get_system_radio_info
     * @remarks [ALEPh:]SYSTem:RADio:INFormation?
     */
    bool get_system_radio_info(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        const RadioControlInformation *radio_control_information = nullptr;
        if (!scpi.get_system_radio_info(radio_control_information) || !radio_control_information) {
            return false;
        }
        nlohmann::ordered_json rci_json;
        to_json(rci_json, *radio_control_information);
        auto msg_packed_rci = nlohmann::ordered_json::to_msgpack(rci_json);
        if (msg_packed_rci.empty()) {
            return false;
        }
        auto base64_str = to_base64(msg_packed_rci.data(), msg_packed_rci.size());
        auto size_str = std::to_string(base64_str.size());
        auto lenght_str_of_size_str = std::to_string(size_str.size());
        value = '#' + lenght_str_of_size_str + size_str + base64_str;
        return true;
    }

    /**
     * @brief set_frequency
     * @remarks [ALEPh:]FREQuency <numeric>
     */
    bool set_frequency(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_frequency(std::stoull(parameter));
    }
    /**
     * @brief get_frequency
     * @remarks [ALEPh:]FREQuency? [MINimum|MAXimum]
     */
    bool get_frequency(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        auto pos = pararmeter.find("?");
        if (pos == std::string::npos) {
            return false;
        }

        auto min_max = pararmeter.substr(pos + 1);
        trim_whitespace(min_max);
        if (min_max.length()) {
            if (range_map.find(min_max) == range_map.end()) {
                return false;
            }
            const RadioControlInformation *radio_control_information = nullptr;
            if (!scpi.get_system_radio_info(radio_control_information) || !radio_control_information) {
                return false;
            }

            if (range_map.at(min_max) == Range::Minimum) {
                value = std::to_string(radio_control_information->minimum_frequency);
            } else if (range_map.at(min_max) == Range::Maximum) {
                value = std::to_string(radio_control_information->maximum_frequency);
            } else {
                return false;
            }
        } else {
            uint64_t frequency = 0;
            if (!scpi.get_frequency(frequency)) {
                return false;
            }
            value = std::to_string(frequency);
        }
        return true;
    }

    /**
     * @brief set_frequency_mode
     * @remarks [ALEPh:]FREQuency:MODe <FIXed|FSCan|MSCan|PSCan|MPSCan|DFSCan>
     */
    bool set_frequency_mode(ScpiExtension &scpi, const std::string &parameter) {
        if (frequency_mode_map.find(parameter) == frequency_mode_map.end()) {
            return false;
        }
        return scpi.set_frequency_mode(frequency_mode_map.at(parameter));
    }
    /**
     * @brief get_frequency_mode
     * @remarks [ALEPh:]FREQuency:MODe?
     */
    bool get_frequency_mode(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        FrequencyMode frequency_mode = FrequencyMode::Fixed;
        if (!scpi.get_frequency_mode(frequency_mode)) {
            return false;
        }
        std::vector<std::string> keys;
        for (auto &iter : frequency_mode_map) {
            if (frequency_mode == iter.second) {
                keys.push_back(iter.first);
            }
        }
        if (!keys.empty()) {
            auto iter = std::max_element(keys.begin(), keys.end(), [](const std::string &a, const std::string &b) {
                return a.length() < b.length();
            });
            if (iter != keys.end()) {
                value = *iter;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief set_start_frequency
     * @remarks [ALEPh:]FREQuency:STARt <numeric>
     */
    bool set_frequency_start(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_start_frequency(std::stoull(parameter));
    }
    /**
     * @brief get_start_frequency
     * @remarks [ALEPh:]FREQuency:STARt?
     */
    bool get_frequency_start(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t frequency = 0;
        if (!scpi.get_start_frequency(frequency)) {
            return false;
        }
        value = std::to_string(frequency);
        return true;
    }

    /**
     * @brief set_stop_frequency
     * @remarks [ALEPh:]FREQuency:STOP <numeric>
     */
    bool set_frequency_stop(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_stop_frequency(std::stoull(parameter));
    }
    /**
     * @brief get_stop_frequency
     * @remarks [ALEPh:]FREQuency:STOP?
     */
    bool get_frequency_stop(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t frequency = 0;
        if (!scpi.get_stop_frequency(frequency)) {
            return false;
        }
        value = std::to_string(frequency);
        return true;
    }

    /**
     * @brief set_step_frequency
     * @remarks [ALEPh:]FREQuency:STEP <numeric>
     */
    bool set_frequency_step(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_step_frequency(std::stoull(parameter));
    }
    /**
     * @brief get_step_frequency
     * @remarks [ALEPh:]FREQuency:STEP?
     */
    bool get_frequency_step(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t frequency = 0;
        if (!scpi.get_step_frequency(frequency)) {
            return false;
        }
        value = std::to_string(frequency);
        return true;
    }

    /**
     * @brief set_span
     * @remarks [ALEPh:]FREQuency:SPAN <numeric>
     */
    bool set_span(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_span(std::stoull(parameter));
    }

    /**
     * @brief get_span
     * @remarks [ALEPh:]FREQuency:SPAN? [MINimum|MAXimum]
     */
    bool get_span(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t span = 0;
        if (!scpi.get_span(span)) {
            return false;
        }
        value = std::to_string(span);
        return true;
    }

    /**
     * @brief set_bandwidth
     * @remarks [ALEPh:]BANDwidth <numeric>
     */
    bool set_bandwidth(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_bandwidth(std::stoull(parameter));
    }
    /**
     * @brief get_bandwidth
     * @remarks [ALEPh:]BANDwidth? [MINimum|MAXimum]
     */
    bool get_bandwidth(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t bandwidth = 0;
        if (!scpi.get_bandwidth(bandwidth)) {
            return false;
        }
        value = std::to_string(bandwidth);
        return true;
    }

    /**
     * @brief set_attenuation
     * @remarks [ALEPh:]ATTenuation <numeric>
     */
    bool set_attenuation(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_attenuation(std::stoi(parameter));
    }
    /**
     * @brief get_attenuation
     * @remarks [ALEPh:]ATTenuation? [MINimum|MAXimum]
     */
    bool get_attenuation(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        auto pos = pararmeter.find("?");
        if (pos == std::string::npos) {
            return false;
        }

        std::string min_max = pararmeter.substr(pos + 1);
        trim_whitespace(min_max);
        if (min_max.length()) {
            if (range_map.find(min_max) == range_map.end()) {
                return false;
            }

            const RadioControlInformation *radio_control_information = nullptr;
            if (!scpi.get_system_radio_info(radio_control_information) || !radio_control_information) {
                return false;
            }

            if (range_map.at(min_max) == Range::Minimum) {
                value = std::to_string(radio_control_information->minimum_attenuation);
            } else if (range_map.at(min_max) == Range::Maximum) {
                value = std::to_string(radio_control_information->maximum_attenuation);
            } else {
                return false;
            }

        } else {
            int32_t attenuation = 0;
            if (!scpi.get_attenuation(attenuation)) {
                return false;
            }
            value = std::to_string(attenuation);
        }
        return true;
    }

    /**
     * @brief set_agc
     * @remarks [ALEPh:]ATTenuation:AUTomation <ON|OFF>
     */
    bool set_attenuation_auto(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_agc(true);
        } else if (parameter == "off") {
            return scpi.set_agc(false);
        }
        return false;
    }
    /**
     * @brief get_agc
     * @remarks [ALEPh:]ATTenuation:AUTomation?
     */
    bool get_attenuation_auto(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool agc = false;
        if (!scpi.get_agc(agc)) {
            return false;
        }
        value = agc ? "on" : "off";
        return true;
    }

    /**
     * @brief set_radio_frequency_mode
     * @remarks [ALEPh:]ATTenuation:RF:MODe <Normal|LowNoise|LowDistort>
     */
    bool set_attenuation_radio_frequency_mode(ScpiExtension &scpi, const std::string &parameter) {
        if (radio_frequency_mode_map.find(parameter) == radio_frequency_mode_map.end()) {
            return false;
        }
        return scpi.set_radio_frequency_mode(radio_frequency_mode_map.at(parameter));
    }
    /**
     * @brief get_radio_frequenc_mode
     * @remarks [ALEPh:]ATTenuation:RF:MODe?
     */
    bool get_attenuation_radio_frequency_mode(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        RadioFrequencyMode radio_frequency_mode = RadioFrequencyMode::Normal;
        if (!scpi.get_radio_frequency_mode(radio_frequency_mode)) {
            return false;
        }
        std::vector<std::string> keys;
        for (auto &iter : radio_frequency_mode_map) {
            if (iter.second == radio_frequency_mode) {
                keys.push_back(iter.first);
            }
        }
        if (!keys.empty()) {
            auto iter = std::max_element(keys.begin(), keys.end(), [](const std::string &a, const std::string &b) {
                return a.length() < b.length();
            });
            if (iter != keys.end()) {
                value = *iter;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief get_calculation_sbw
     * @remarks [ALEPh:]CALCulation:SBW?
     */
    bool get_calculation_sbw(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        uint64_t sbw = 0;
        if (!scpi.get_sbw(sbw)) {
            return false;
        }
        value = std::to_string(sbw);
        return true;
    }

    /**
     * @brief set_rbw
     * @remarks [ALEPh:]CALCulation:RBW <numeric>
     */
    bool set_calculation_rbw(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_rbw(std::stoull(parameter));
    }

    /**
     * @brief get_rbw
     * @remarks [ALEPh:]CALCulation:RBW?
     */
    bool get_calculation_rbw(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        uint64_t rbw = 0;
        if (!scpi.get_rbw(rbw)) {
            return false;
        }
        value = std::to_string(rbw);
        return true;
    }

    /**
     * @brief set_arc
     * @remarks [ALEPh:]CALCulation:RBW:AUTomation <ON|OFF>
     */
    bool set_calculation_rbw_auto(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_arc(true);
        } else if (parameter == "off") {
            return scpi.set_arc(false);
        }
        return false;
    }

    /**
     * @brief get_arc
     * @remarks [ALEPh:]CALCulation:RBW:AUTomation?
     */
    bool get_calculation_rbw_auto(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        bool arc = false;
        if (!scpi.get_arc(arc)) {
            return false;
        }
        value = arc ? "on" : "off";
        return true;
    }

    /**
     * @brief set_calculation_pscan_bandwidth
     * @remarks [ALEPh:]CALCulation:PSCan:BANDwidth <numeric>
     */
    bool set_calculation_pscan_bandwidth(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_pscan_bandwidth(std::stoull(parameter));
    }
    /**
     * @brief get_calculation_pscan_bandwidth
     * @remarks [ALEPh:]CALCulation:PSCan:BANDwidth?
     */
    bool get_calculation_pscan_bandwidth(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        uint64_t pscan_bandwidth = 0;
        if (!scpi.get_pscan_bandwidth(pscan_bandwidth)) {
            return false;
        }
        value = std::to_string(pscan_bandwidth);
        return true;
    }

    /**
     * @brief set_calculation_pscan_bandwidth_auto
     * @remarks [ALEPh:]CALCulation:PSCan:BANDwidth:AUTomation <ON|OFF>
     */
    bool set_calculation_pscan_bandwidth_auto(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_pscan_bandwidth_auto(true);
        } else if (parameter == "off") {
            return scpi.set_pscan_bandwidth_auto(false);
        }
        return false;
    }
    /**
     * @brief get_calculation_pscan_bandwidth_auto
     * @remarks [ALEPh:]CALCulation:PSCan:BANDwidth:AUTomation?
     */
    bool get_calculation_pscan_bandwidth_auto(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        bool pscan_bandwidth_auto = false;
        if (!scpi.get_pscan_bandwidth_auto(pscan_bandwidth_auto)) {
            return false;
        }
        value = pscan_bandwidth_auto ? "on" : "off";
        return true;
    }

    /**
     * @brief set_calculation_pscan_step_auto
     * @remarks [ALEPh:]CALCulation:PSCan:STEP:AUTomation <ON|OFF>
     */
    bool set_calculation_pscan_step_auto(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_pscan_step_auto(true);
        } else if (parameter == "off") {
            return scpi.set_pscan_step_auto(false);
        }
        return false;
    }
    /**
     * @brief get_calculation_pscan_step_auto
     * @remarks [ALEPh:]CALCulation:PSCan:STEP:AUTomation?
     */
    bool get_calculation_pscan_step_auto(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        bool pscan_step_auto = false;
        if (!scpi.get_pscan_step_auto(pscan_step_auto)) {
            return false;
        }
        value = pscan_step_auto ? "on" : "off";
        return true;
    }

    /**
     * @brief set_calculation_pscan_fast
     * @remarks [ALEPh:]CALCulation:PSCan:FAST <ON|OFF>
     */
    bool set_calculation_pscan_fast(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_pscan_fast(true);
        } else if (parameter == "off") {
            return scpi.set_pscan_fast(false);
        }
        return false;
    }
    /**
     * @brief get_calculation_pscan_fast
     * @remarks [ALEPh:]CALCulation:PSCan:FAST?
     */
    bool get_calculation_pscan_fast(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        bool pscan_fast = false;
        if (!scpi.get_pscan_fast(pscan_fast)) {
            return false;
        }
        value = pscan_fast ? "on" : "off";
        return true;
    }

    /**
     * @brief set_demodulation
     * @remarks [ALEPh:]DEModulation <AM|FM|PM|CW|LSB|USB|PULSe|IQ>
     */
    bool set_demodulation(ScpiExtension &scpi, const std::string &parameter) {
        if (demodulation_map.find(parameter) == demodulation_map.end()) {
            return false;
        }
        return scpi.set_demodulation(demodulation_map.at(parameter));
    }
    /**
     * @brief get_demodulation
     * @remarks [ALEPh:]DEModulation?
     */
    bool get_demodulation(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        Demodulation demodulation = Demodulation::AM;
        if (!scpi.get_demodulation(demodulation)) {
            return false;
        }
        std::vector<std::string> keys;
        for (auto &iter : demodulation_map) {
            if (iter.second == demodulation) {
                keys.push_back(iter.first);
            }
        }
        if (!keys.empty()) {
            auto iter = std::max_element(keys.begin(), keys.end(), [](const std::string &a, const std::string &b) {
                return a.length() < b.length();
            });
            if (iter != keys.end()) {
                value = *iter;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief set_demodulation_bandwidth
     * @remarks [ALEPh:]DEModulation:BANDwidth <numeric>
     */
    bool set_demodulation_bandwidth(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_demodulation_bandwidth(std::stoull(parameter));
    }
    /**
     * @brief get_demodulation_bandwidth
     * @remarks [ALEPh:]DEModulation:BANDwidth?
     */
    bool get_demodulation_bandwidth(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t demodulation_bandwidth = 0;
        if (!scpi.get_demodulation_bandwidth(demodulation_bandwidth)) {
            return false;
        }
        value = std::to_string(demodulation_bandwidth);
        return true;
    }

    /**
     * @brief set_measure_squelch
     * @remarks [ALEPh:]MEASure:SQUelch <ON|OFF>
     */
    bool set_measure_squelch(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_measure_squelch(true);
        } else if (parameter == "off") {
            return scpi.set_measure_squelch(false);
        }
        return false;
    }
    /**
     * @brief get_measure_squelch
     * @remarks [ALEPh:]MEASure:SQUelch?
     */
    bool get_measure_squelch(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool squelch = false;
        if (!scpi.get_measure_squelch(squelch)) {
            return false;
        }
        value = squelch ? "on" : "off";
        return true;
    }

    /**
     * @brief set_measure_threshold
     * @remarks [ALEPh:]MEASure:THReshold <numeric>
     */
    bool set_measure_threshold(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_threshold(std::stoi(parameter));
    }
    /**
     * @brief get_measure_threshold
     * @remarks [ALEPh:]MEASure:THReshold?
     */
    bool get_measure_threshold(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        int32_t threshold = 0;
        if (!scpi.get_measure_threshold(threshold)) {
            return false;
        }
        value = std::to_string(threshold);
        return true;
    }

    /**
     * @brief set_measure_dwell_time
     * @remarks [ALEPh:]MEASure:DWELl <numeric>
     */
    bool set_measure_dwell_time(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_dwell_time(std::stoul(parameter));
    }
    /**
     * @brief get_measure_dwell_time
     * @remarks [ALEPh:]MEASure:DWELl?
     */
    bool get_measure_dwell_time(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint32_t dwell_time = 0;
        if (!scpi.get_measure_dwell_time(dwell_time)) {
            return false;
        }
        value = std::to_string(dwell_time);
        return true;
    }

    /**
     * @brief set_measure_time
     * @remarks [ALEPh:]MEASure:TIMe <numeric>
     */
    bool set_measure_time(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_time(std::stoul(parameter));
    }
    /**
     * @brief get_measure_time
     * @remarks [ALEPh:]MEASure:TIMe?
     */
    bool get_measure_time(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint32_t time = 0;
        if (!scpi.get_measure_time(time)) {
            return false;
        }
        value = std::to_string(time);
        return true;
    }

    /**
     * @brief set_measure_detection
     * @remarks [ALEPh:]MEASure:DETection <FAST|PEAK|AVERage|VALLey|RMS>
     */
    bool set_measure_detection(ScpiExtension &scpi, const std::string &parameter) {
        if (detection_map.find(parameter) == detection_map.end()) {
            return false;
        }
        return scpi.set_measure_detection(detection_map.at(parameter));
    }
    /**
     * @brief get_measure_detection
     * @remarks [ALEPh:]MEASure:DETection?
     */
    bool get_measure_detection(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        Detection detection = Detection::Fast;
        if (!scpi.get_measure_detection(detection)) {
            return false;
        }
        std::vector<std::string> keys;
        for (auto &iter : detection_map) {
            if (iter.second == detection) {
                keys.push_back(iter.first);
            }
        }
        if (!keys.empty()) {
            auto iter = std::max_element(keys.begin(), keys.end(), [](const std::string &a, const std::string &b) {
                return a.length() < b.length();
            });
            if (iter != keys.end()) {
                value = *iter;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief set_measure_bandwidth_xdb
     * @remarks [ALEPh:]MEASure:BANDwidth:XDB <numeric>
     */
    bool set_measure_bandwidth_xdb(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_bandwidth_xdb(std::stoul(parameter));
    }
    /**
     * @brief get_measure_bandwidth_xdb
     * @remarks [ALEPh:]MEASure:BANDwidth:XDB?
     */
    bool get_measure_bandwidth_xdb(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        uint32_t bandwidth_xdb = 0;
        if (!scpi.get_measure_bandwidth_xdb(bandwidth_xdb)) {
            return false;
        }
        value = std::to_string(bandwidth_xdb);
        return true;
    }

    /**
     * @brief set_measure_bandwidth_beta
     * @remarks [ALEPh:]MEASure:BANDwidth:BETa <numeric>
     */
    bool set_measure_bandwidth_beta(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_bandwidth_beta(std::stoul(parameter));
    }
    /**
     * @brief get_measure_bandwidth_beta
     * @remarks [ALEPh:]MEASure:BANDwidth:BETa?
     */
    bool get_measure_bandwidth_beta(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        uint32_t bandwidth_beta = 0;
        if (!scpi.get_measure_bandwidth_beta(bandwidth_beta)) {
            return false;
        }
        value = std::to_string(bandwidth_beta);
        return true;
    }

    /**
     * @brief set_measure_demodulation
     * @remarks [ALEPh:]MEASure:DEModulation <AM|FM|PM|CW|LSB|USB|PULSe|IQ>
     */
    bool set_measure_demodulation(ScpiExtension &scpi, const std::string &parameter) {
        if (demodulation_map.find(parameter) == demodulation_map.end()) {
            return false;
        }
        return scpi.set_measure_demodulation(demodulation_map.at(parameter));
    }
    /**
     * @brief get_measure_demodulation
     * @remarks [ALEPh:]MEASure:DEModulation?
     */
    bool get_measure_demodulation(ScpiExtension &scpi, const std::string &parameter, std::string &value) {
        Demodulation demodulation = Demodulation::AM;
        if (!scpi.get_measure_demodulation(demodulation)) {
            return false;
        }
        std::vector<std::string> keys;
        for (auto &iter : demodulation_map) {
            if (iter.second == demodulation) {
                keys.push_back(iter.first);
            }
        }
        if (!keys.empty()) {
            auto iter = std::max_element(keys.begin(), keys.end(), [](const std::string &a, const std::string &b) {
                return a.length() < b.length();
            });
            if (iter != keys.end()) {
                value = *iter;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief set_measure_dfind_mode
     * @remarks [ALEPh:]MEASure:DFINd:MODe <NORMal|FEEBleness|GATe>
     */
    bool set_measure_dfind_mode(ScpiExtension &scpi, const std::string &parameter) {
        if (dfind_mode_map.find(parameter) == dfind_mode_map.end()) {
            return false;
        }
        return scpi.set_measure_dfind_mode(dfind_mode_map.at(parameter));
    }
    /**
     * @brief get_measure_dfind_mode
     * @remarks [ALEPh:]MEASure:DFINd:MODe?
     */
    bool get_measure_dfind_mode(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        DFindMode dfind_mode = DFindMode::Normal;
        if (!scpi.get_measure_dfind_mode(dfind_mode)) {
            return false;
        }
        std::vector<std::string> keys;
        for (auto &iter : dfind_mode_map) {
            if (iter.second == dfind_mode) {
                keys.push_back(iter.first);
            }
        }
        if (!keys.empty()) {
            auto iter = std::max_element(keys.begin(), keys.end(), [](const std::string &a, const std::string &b) {
                return a.length() < b.length();
            });
            if (iter != keys.end()) {
                value = *iter;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief set_measure_dfind_average_time
     * @remarks [ALEPh:]MEASure:DFINd:TIMe <numeric>
     */
    bool set_measure_dfind_average_time(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_dfind_average_time(std::stoul(parameter));
    }
    /**
     * @brief get_measuere_dfind_average_time
     * @remarks [ALEPh:]MEASure:DFINd:TIMe?
     */
    bool get_measure_dfind_average_time(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint32_t dfind_average_time = 0;
        if (!scpi.get_measure_dfind_average_time(dfind_average_time)) {
            return false;
        }
        value = std::to_string(dfind_average_time);
        return true;
    }

    /**
     * @brief set_measure_dfind_level_threshold
     * @remarks [ALEPh:]MEASure:DFINd:THReshold <numeric>
     */
    bool set_measure_dfind_level_threshold(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_dfind_level_threshold(std::stoi(parameter));
    }
    /**
     * @brief get_measure_dfind_level_threshold
     * @remarks [ALEPh:]MEASure:DFINd:THReshold?
     */
    bool get_measure_dfind_level_threshold(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        int32_t dfind_level_threshold = 0;
        if (!scpi.get_measure_dfind_level_threshold(dfind_level_threshold)) {
            return false;
        }
        value = std::to_string(dfind_level_threshold);
        return true;
    }

    /**
     * @brief set_measure_dfind_quality_threshold
     * @remarks [ALEPh:]MEASure:DFINd:QUALity <numeric>
     */
    bool set_measure_dfind_quality_threshold(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_dfind_quality_threshold(std::stoi(parameter));
    }
    /**
     * @brief get_measure_dfind_quality_threshold
     * @remarks [ALEPh:]MEASure:DFINd:QUAlity?
     */
    bool get_measure_dfind_quality_threshold(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        int32_t dfind_quality_threshold = 0;
        if (!scpi.get_measure_dfind_quality_threshold(dfind_quality_threshold)) {
            return false;
        }
        value = std::to_string(dfind_quality_threshold);
        return true;
    }

    /**
     * @brief set_measure_dfind_bandwidth
     * @remarks [ALEPh:]MEASure:DFINd:BANDwidth <numeric>
     */
    bool set_measure_dfind_bandwidth(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_dfind_bandwidth(std::stoull(parameter));
    }
    /**
     * @brief get_measure_dfind_bandwidth
     * @remarks [ALEPh:]MEASure:DFINd:BANDwidth?
     */
    bool get_measure_dfind_bandwidth(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t dfind_bandwidth = 0;
        if (!scpi.get_measure_dfind_bandwidth(dfind_bandwidth)) {
            return false;
        }
        value = std::to_string(dfind_bandwidth);
        return true;
    }

    /**
     * @brief set_measure_dfind_rbw
     * @remarks [ALEPh:]MEASure:DFINd:RBW <numeric>
     */
    bool set_measure_dfind_rbw(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_dfind_rbw(std::stoull(parameter));
    }
    /**
     * @brief get_measure_dfind_rbw
     * @remarks [ALEPh:]MEASure:DFINd:RBW?
     */
    bool get_measure_dfind_rbw(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t dfind_rbw = 0;
        if (!scpi.get_measure_dfind_rbw(dfind_rbw)) {
            return false;
        }
        value = std::to_string(dfind_rbw);
        return true;
    }

    /**
     * @brief set_measure_dfind_spectrum_output
     * @remarks [ALEPh:]MEASure:DFINd:SPECtrum:OUTPut <numeric>
     */
    bool set_measure_dfind_spectrum_output(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_dfind_spectrum_output(std::stoul(parameter));
    }

    /**
     * @brief get_measure_dfind_spectrum_output
     * @remarks [ALEPh:]MEASure:DFINd:SPECtrum:OUTPut?
     */
    bool get_measure_dfind_spectrum_output(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint32_t dfind_spectrum_output_index = 0;
        if (!scpi.get_measure_dfind_spectrum_output(dfind_spectrum_output_index)) {
            return false;
        }
        value = std::to_string(dfind_spectrum_output_index);
        return true;
    }

    /**
     * @brief set_measure_signal
     * @remarks [ALEPh:]MEASure:SIGNal <ON|OFF>
     */
    bool set_measure_signal(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_measure_signal(true);
        } else if (parameter == "off") {
            return scpi.set_measure_signal(false);
        }
        return false;
    }
    /**
     * @brief set_measure_signal
     * @remarks [ALEPh:]MEASure:SIGNal?
     */
    bool get_measure_signal(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool measure_signal = false;
        if (!scpi.get_measure_signal(measure_signal)) {
            return false;
        }
        value = measure_signal ? "on" : "off";
        return true;
    }

    /**
     * @brief set_measure_signal_threshold
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold <numeric>
     */
    bool set_measure_signal_threshold(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_signal_threshold(std::stoi(parameter));
    }

    /**
     * @brief get_measure_signal_threshold
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold?
     */
    bool get_measure_signal_threshold(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        int32_t signal_threshold = 0;
        if (!scpi.get_measure_signal_threshold(signal_threshold)) {
            return false;
        }
        value = std::to_string(signal_threshold);
        return true;
    }

    /**
     * @brief set_measure_signal_threshold_auto
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold:AUTomation <ON|OFF>
     */
    bool set_measure_signal_threshold_auto(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_measure_signal_threshold_auto(true);
        } else if (parameter == "off") {
            return scpi.set_measure_signal_threshold_auto(false);
        }
        return false;
    }

    /**
     * @brief get_measure_signal_threshold_auto
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold:AUTomation?
     */
    bool get_measure_signal_threshold_auto(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool signal_threshold_auto = false;
        if (!scpi.get_measure_signal_threshold_auto(signal_threshold_auto)) {
            return false;
        }
        value = signal_threshold_auto ? "on" : "off";
        return true;
    }

    /**
     * @brief set_measure_signal_threshold_tolerance
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold:TOLerance <numeric>
     */
    bool set_measure_signal_threshold_tolerance(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_signal_threshold_tolerance(std::stoi(parameter));
    }
    /**
     * @brief get_measure_signal_threshold_tolerance
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold:TOLerance?
     */
    bool get_measure_signal_threshold_tolerance(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        int32_t signal_threshold_tolerance = 0;
        if (!scpi.get_measure_signal_threshold_tolerance(signal_threshold_tolerance)) {
            return false;
        }
        value = std::to_string(signal_threshold_tolerance);
        return true;
    }

    /**
     * @brief set_measure_signal_bandwidth_concatenation
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:CONCatenation <numeric>
     */
    bool set_measure_signal_bandwidth_concatenation(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_signal_bandwidth_concatenation(std::stoull(parameter));
    }
    /**
     * @brief get_measure_signal_bandwidth_concatenation
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:CONCatenation?
     */
    bool get_measure_signal_bandwidth_concatenation(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t dfind_signal_concatenation_bandwidth = 0;
        if (!scpi.get_measure_signal_bandwidth_concatenation(dfind_signal_concatenation_bandwidth)) {
            return false;
        }
        value = std::to_string(dfind_signal_concatenation_bandwidth);
        return true;
    }

    /**
     * @brief set_measure_signal_bandwidth_minimum
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:MINimum <numeric>
     */
    bool set_measure_signal_bandwidth_minimum(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_signal_bandwidth_minimum(std::stoull(parameter));
    }
    /**
     * @brief get_measure_signal_banwidth_minimum
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:MINimum?
     */
    bool get_measure_signal_bandwidth_minimum(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t signal_minmum_bandwidth = 0;
        if (!scpi.get_measure_signal_bandwidth_minimum(signal_minmum_bandwidth)) {
            return false;
        }
        value = std::to_string(signal_minmum_bandwidth);
        return true;
    }

    /**
     * @brief set_measure_signal_bandwidth_maximum
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:MAXimum <numeric>
     */
    bool set_measure_signal_bandwidth_maximum(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_measure_signal_bandwidth_maximum(std::stoull(parameter));
    }
    /**
     * @brief get_measure_dfind_signal_banwidth_maximum
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:MAXimum?
     */
    bool get_measure_signal_bandwidth_maximum(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint64_t signal_maximum_bandwidth = 0;
        if (!scpi.get_measure_signal_bandwidth_maximum(signal_maximum_bandwidth)) {
            return false;
        }
        value = std::to_string(signal_maximum_bandwidth);
        return true;
    }

    /**
     * @brief set_mscan_count
     * @remarks [ALEPh:]MSCan:COUNt <numeric>
     */
    bool set_mscan_count(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_mscan_count(std::stoul(parameter));
    }
    /**
     * @brief get_mscan_count
     * @remarks [ALEPh:]MSCan:COUNt?
     */
    bool get_mscan_count(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint32_t mscan_count = 0;
        if (!scpi.get_mscan_count(mscan_count)) {
            return false;
        }
        value = std::to_string(mscan_count);
        return true;
    }

    /**
     * @brief set_mscan_content
     * @remarks [ALEPh:]MSCan:CONTent <index>,<frequency>,<bandwidth>,<AM|FM|PM|CW|LSB|USB|PULSe|IQ>
     */
    bool set_mscan_content(ScpiExtension &scpi, const std::string &parameter) {
        MScanControlParameter mscan_control_parameter;
        std::vector<std::string> parameters;
        split(parameters, parameter, ",");
        if (parameters.size() < 4) {
            return false;
        }

        auto index = std::stoi(parameters[0]);
        Demodulation demodulation = Demodulation::AM;
        if (demodulation_map.find(parameters[3]) != demodulation_map.end()) {
            demodulation = demodulation_map.at(parameters[3]);
        }
        mscan_control_parameter.frequency = std::stoull(parameters[1]);
        mscan_control_parameter.bandwidth = std::stoull(parameters[2]);
        mscan_control_parameter.demodulation = demodulation;
        mscan_control_parameter.enabled = true;

        return scpi.set_mscan_content(index, mscan_control_parameter);
    }
    /**
     * @brief get_mscan_content
     * @remarks [ALEPh:]MSCan:CONTent? <index>
     */
    bool get_mscan_content(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        auto pos = pararmeter.find("?");
        if (pos == std::string::npos) {
            return false;
        }

        auto index = std::stoul(pararmeter.substr(pos + 1));
        const MScanControlParameter *mscan_control_parameter = nullptr;
        if (!scpi.get_mscan_content(index, mscan_control_parameter) || !mscan_control_parameter) {
            return false;
        }

        std::string demodulation;
        std::vector<std::string> keys;
        for (auto &iter : demodulation_map) {
            if (iter.second == mscan_control_parameter->demodulation) {
                keys.push_back(iter.first);
            }
        }
        if (!keys.empty()) {
            auto iter = std::max_element(keys.begin(), keys.end(), [](const std::string &a, const std::string &b) {
                return a.length() < b.length();
            });
            if (iter != keys.end()) {
                demodulation = *iter;
            }
        }

        value = '"' +
                std::to_string(mscan_control_parameter->frequency) + "," +
                std::to_string(mscan_control_parameter->bandwidth) + "," +
                demodulation +
                '"';
        return true;
    }

    /**
     * @brief set_mpscan_count
     * @remarks [ALEPh:]MPSCan:COUNt <numeric>
     */
    bool set_mpscan_count(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_mpscan_count(std::stoul(parameter));
    }
    /**
     * @brief get_mpscan_count
     * @remarks [ALEPh:]MPSCan:COUNt?
     */
    bool get_mpscan_count(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint32_t mpscan_count = 0;
        if (!scpi.get_mpscan_count(mpscan_count)) {
            return false;
        }
        value = std::to_string(mpscan_count);
        return true;
    }

    /**
     * @brief set_mpscan_content
     * @remarks [ALEPh:]MPSCan:CONTent <index>,<start_frequency>,<stop_frequency>,<step_frequency>
     */
    bool set_mpscan_content(ScpiExtension &scpi, const std::string &parameter) {
        ScanControlParameter scan_control_parameter;
        std::vector<std::string> parameters;
        split(parameters, parameter, ",");
        if (parameters.size() < 4) {
            return false;
        }

        auto index = std::stoi(parameters[0]);
        scan_control_parameter.start_frequency = std::stoull(parameters[1]);
        scan_control_parameter.stop_frequency = std::stoull(parameters[2]);
        scan_control_parameter.step_frequency = std::stoull(parameters[3]);

        return scpi.set_mpscan_content(index, scan_control_parameter);
    }
    /**
     * @brief get_mpscan_content
     * @remarks [ALEPh:]MPSCan:CONTent? <index>
     */
    bool get_mpscan_content(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        auto pos = pararmeter.find("?");
        if (pos == std::string::npos) {
            return false;
        }

        auto index = std::stoul(pararmeter.substr(pos + 1));
        const ScanControlParameter *scan_control_parameter = nullptr;
        if (!scpi.get_mpscan_content(index, scan_control_parameter) || !scan_control_parameter) {
            return false;
        }

        value = '"' +
                std::to_string(scan_control_parameter->start_frequency) + "," +
                std::to_string(scan_control_parameter->stop_frequency) + "," +
                std::to_string(scan_control_parameter->step_frequency) +
                '"';
        return true;
    }

    /**
     * @brief set_ddc_count
     * @remarks [ALEPh:]DDC:COUNt <numeric>
     */
    bool set_ddc_count(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_ddc_count(std::stoul(parameter));
    }
    /**
     * @brief get_ddc_count
     * @remarks [ALEPh:]DDC:COUNt?
     */
    bool get_ddc_count(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        uint32_t ddc_count = 0;
        if (!scpi.get_ddc_count(ddc_count)) {
            return false;
        }
        value = std::to_string(ddc_count);
        return true;
    }

    /**
     * @brief set_ddc_content
     * @remarks [ALEPh:]DDC:CONTent <index>,<frequency>,<bandwidth>,<AM|FM|PM|CW|LSB|USB|PULSe|IQ>,<ON|OFF>
     */
    bool set_ddc_content(ScpiExtension &scpi, const std::string &parameter) {
        DDCControlParameter ddc_control_parameter;
        std::vector<std::string> parameters;
        split(parameters, parameter, ",");
        if (parameters.size() < 5) {
            return false;
        }

        auto index = std::stoi(parameters[0]);
        if (parameters[4] == "on") {
            ddc_control_parameter.enabled = true;
        } else if (parameters[4] == "off") {
            ddc_control_parameter.enabled = false;
        } else {
            return false;
        }

        Demodulation demodulation = Demodulation::AM;
        if (demodulation_map.find(parameters[3]) == demodulation_map.end()) {
            return false;
        }
        demodulation = demodulation_map.at(parameters[3]);
        ddc_control_parameter.frequency = std::stoull(parameters[1]);
        ddc_control_parameter.bandwidth = std::stoull(parameters[2]);
        ddc_control_parameter.demodulation = demodulation;

        return scpi.set_ddc_content(index, ddc_control_parameter);
    }
    /**
     * @brief get_ddc_content
     * @remarks [ALEPh:]DDC:CONTent? <index>
     */
    bool get_ddc_content(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        auto pos = pararmeter.find("?");
        if (pos == std::string::npos) {
            return false;
        }

        auto index = std::stoul(pararmeter.substr(pos + 1));
        const DDCControlParameter *ddc_control_parameter = nullptr;
        if (!scpi.get_ddc_content(index, ddc_control_parameter) || !ddc_control_parameter) {
            return false;
        }

        std::string demodulation;
        std::vector<std::string> keys;
        for (auto &iter : demodulation_map) {
            if (iter.second == ddc_control_parameter->demodulation) {
                keys.push_back(iter.first);
            }
        }
        if (!keys.empty()) {
            auto iter = std::max_element(keys.begin(), keys.end(), [](const std::string &a, const std::string &b) {
                return a.length() < b.length();
            });
            if (iter != keys.end()) {
                demodulation = *iter;
            }
        }

        value = '"' +
                std::to_string(ddc_control_parameter->frequency) + "," +
                std::to_string(ddc_control_parameter->bandwidth) + "," +
                demodulation + "," +
                (ddc_control_parameter->enabled ? "on" : "off") +
                '"';
        return true;
    }

    /**
     * @brief add_antenna
     * @remarks [ALEPh:]ANTenna:APPend #<messagepacked_base64_antenna_string>
     */
    bool set_antenna_append(ScpiExtension &scpi, const std::string &parameter) {
        try {
            auto pos = parameter.find("#");
            if (pos == std::string::npos) {
                return false;
            }

            auto msg_packed_antenna = from_base64(parameter.substr(pos + 1));
            if (msg_packed_antenna.empty()) {
                return false;
            }
            auto antenna_json = nlohmann::ordered_json::from_msgpack(msg_packed_antenna);
            if (antenna_json.empty()) {
                return false;
            }

            if (!antenna_json.contains("antenna_type") || antenna_json.at("antenna_type").is_null() || antenna_json.at("antenna_type").type() != nlohmann::json::value_t::number_unsigned) {
                return false;
            }

            if (antenna_json.find("id") == antenna_json.end() ||
                is_empty_uuid(antenna_json.at("id").get<std::string>()) ||
                !is_valid_uuid(antenna_json.at("id").get<std::string>())) {
                antenna_json["id"] = generate_uuid();
            }
            AntennaType antenna_type = antenna_json.at("antenna_type").get<AntennaType>();
            if (antenna_type == AntennaType::Monitoring) {
                MonitoringAntennaInfo antenna_info;
                from_json(antenna_json, antenna_info);
                return scpi.add_antenna(antenna_info);
            } else if (antenna_type == AntennaType::DirectionFinding) {
                CircularDFindAntennaInfo antenna_info;
                from_json(antenna_json, antenna_info);
                return scpi.add_antenna(antenna_info);
            } else {
                return false;
            }

        } catch (std::exception &ex) {
            std::cerr << RED << ex.what() << RESET << std::endl;
            return false;
        }
    }

    /**
     * @brief remove_antenna
     * @remarks [ALEPh:]ANTenna:REMove <antennd_id_string>
     */
    bool set_antenna_remove(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter.length() < 2 || parameter[0] != '"' || parameter[parameter.length() - 1] != '"') {
            return false;
        }

        auto temp_parameter = parameter.substr(1, parameter.length() - 2);
        if (is_empty_uuid(temp_parameter) || !is_valid_uuid(temp_parameter)) {
            return false;
        }
        return scpi.remove_antenna(temp_parameter);
    }

    /**
     * @brief get_antenna_id
     * @remarks [ALEPh:]ANTenna:ID?
     */
    bool get_antenna_id(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        std::vector<std::string> antenna_ids;
        if (!scpi.get_antenna_id(antenna_ids)) {
            return false;
        }

        for (auto &it : antenna_ids) {
            value += it + ",";
        }
        if (!value.empty()) {
            value.pop_back();
            value = '"' + value + '"';
        }
        return true;
    }

    /**
     * @brief get_antenna_info
     * @remarks [ALEPh:]ANTenna:INFormation? <id>
     */
    bool get_antenna_info(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        auto pos = pararmeter.find("?");
        if (pos == std::string::npos) {
            return false;
        }

        auto id = pararmeter.substr(pos + 1);
        trim_whitespace(id);
        std::string base64_str;
        if (id.empty()) {
            std::vector<std::string> ids;
            if (!scpi.get_antenna_id(ids) || ids.empty()) {
                return false;
            }

            nlohmann::ordered_json antenna_set_json;
            for (auto &it : ids) {
                AntennaInfo *antenna_info = nullptr;
                if (!scpi.get_antenna_info(it, antenna_info) || !antenna_info) {
                    continue;
                }
                nlohmann::ordered_json antenna_json;
                to_json(antenna_json, *antenna_info);
                antenna_set_json.push_back(antenna_json);
            }
            auto msg_packed_antenna = nlohmann::ordered_json::to_msgpack(antenna_set_json);
            if (msg_packed_antenna.empty()) {
                return false;
            }
            base64_str = to_base64(msg_packed_antenna.data(), msg_packed_antenna.size());
        } else {
            if (is_empty_uuid(id) || !is_valid_uuid(id)) {
                return false;
            }
            AntennaInfo *antenna_info = nullptr;
            if (!scpi.get_antenna_info(id, antenna_info) || !antenna_info) {
                return false;
            }
            nlohmann::ordered_json antenna_json;
            to_json(antenna_json, *antenna_info);
            auto msg_packed_antenna = nlohmann::ordered_json::to_msgpack(antenna_json);
            if (msg_packed_antenna.empty()) {
                return false;
            }
            base64_str = to_base64(msg_packed_antenna.data(), msg_packed_antenna.size());
            // std::cout << value << std::endl;
        }
        if (base64_str.empty()) {
            return false;
        }

        auto size_str = std::to_string(base64_str.size());
        auto lenght_str_of_size_str = std::to_string(size_str.size());
        value = '#' + lenght_str_of_size_str + size_str + base64_str;

        return true;
    }

    /**
     * @brief select_antenna
     * @remarks [ALEPh:]ANTenna:SELect <antennd_id_string>
     */
    bool set_antenna_select(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter.length() < 2 || parameter[0] != '"' || parameter[parameter.length() - 1] != '"') {
            return false;
        }

        auto temp_parameter = parameter.substr(1, parameter.length() - 2);
        if (is_empty_uuid(temp_parameter) || !is_valid_uuid(temp_parameter)) {
            return false;
        }
        return scpi.select_antenna(temp_parameter);
    }
    /**
     * @brief get_selected_antenna
     * @remarks [ALEPh:]ANTenna:SELect?
     */
    bool get_antenna_select(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        std::string antenna_id;
        std::string antenna_name;
        if (!scpi.get_selected_antenna(antenna_id, antenna_name)) {
            return false;
        }
        value = '"' +
                antenna_id + "," + antenna_name +
                '"';
        return true;
    }

    /**
     * @brief set_aac
     * @remarks [ALEPh:]ANTenna:SElect:AUTomation <ON|OFF>
     */
    bool set_antenna_select_auto(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_aac(true);
        } else if (parameter == "off") {
            return scpi.set_aac(false);
        }
        return false;
    }
    /**
     * @brief get_aac
     * @remarks [ALEPh:]ANTenna:SELect:AUTomation?
     */
    bool get_antenna_select_auto(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool aac = false;
        if (!scpi.get_aac(aac)) {
            return false;
        }
        value = aac ? "on" : "off";
        return true;
    }

    /**
     * @brief set_polarization
     * @remarks [ALEPh:]ANTenna:SELect:POLarization <HORizontal|VERTical>
     */
    bool set_antenna_select_polarization(ScpiExtension &scpi, const std::string &parameter) {
        if (polarization_map.find(parameter) == polarization_map.end()) {
            return false;
        }
        return scpi.set_polarization(polarization_map.at(parameter));
    }
    /**
     * @brief get_polarization
     * @remarks [ALEPh:]ANTenna:SELect:POLarization?
     */
    bool get_antenna_select_polarization(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        Polarization polarization = Polarization::Vertical;
        if (!scpi.get_polarization(polarization)) {
            return false;
        }
        std::vector<std::string> keys;
        for (auto &iter : polarization_map) {
            if (iter.second == polarization) {
                keys.push_back(iter.first);
            }
        }
        if (!keys.empty()) {
            auto iter = std::max_element(keys.begin(), keys.end(), [](const std::string &a, const std::string &b) {
                return a.length() < b.length();
            });
            if (iter != keys.end()) {
                value = *iter;
                return true;
            }
        }
        return false;
    }

    /**
     * @brief set_level_calibration
     * @remarks [ALEPh:]CALibration:LEVel <ON|OFF>
     */
    bool set_calibration_level(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_level_calibration(true);
        } else if (parameter == "off") {
            return scpi.set_level_calibration(false);
        }
        return false;
    }
    /**
     * @brief get_level_calibration
     * @remarks [ALEPh:]CALibration:LEVel?
     */
    bool get_calibration_level(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool level_calibration = false;
        if (!scpi.get_level_calibration(level_calibration)) {
            return false;
        }
        value = level_calibration ? "on" : "off";
        return true;
    }

    /**
     * @brief set_value_of_level_calibration
     * @remarks [ALEPh:]CALibration:LEVel:VALue <value>
     */
    bool set_calibration_level_value(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_value_of_level_calibration(std::stoi(parameter));
    }
    /**
     * @brief get_value_of_level_calibration
     * @remarks [ALEPh:]CALibration:LEVel:VALue?
     */
    bool get_calibration_level_value(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        int16_t level_calibration_value = 0;
        if (!scpi.get_value_of_level_calibration(level_calibration_value)) {
            return false;
        }
        value = std::to_string(level_calibration_value);
        return true;
    }

    /**
     * @brief set_spectrum_calibration
     * @remarks [ALEPh:]CALibration:SPECtrum <ON|OFF>
     */
    bool set_calibration_spectrum(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_spectrum_calibration(true);
        } else if (parameter == "off") {
            return scpi.set_spectrum_calibration(false);
        }
        return false;
    }
    /**
     * @brief get_spectrum_calibration
     * @remarks [ALEPh:]CALibration:SPECtrum?
     */
    bool get_calibration_spectrum(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool spectrum_calibration = false;
        if (!scpi.get_spectrum_calibration(spectrum_calibration)) {
            return false;
        }
        value = spectrum_calibration ? "on" : "off";
        return true;
    }

    /**
     * @brief set_dfind_character_calibration
     * @remarks [ALEPh:]CALibration:DFINd:CHARacter <ON|OFF>
     */
    bool set_calibration_dfind_character(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_dfind_character_calibration(true);
        } else if (parameter == "off") {
            return scpi.set_dfind_character_calibration(false);
        }
        return false;
    }
    /**
     * @brief get_dfind_character_calibration
     * @remarks [ALEPh:]CALibration:DFINd:CHARacter?
     */
    bool get_calibration_dfind_character(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool dfind_character_calibration = false;
        if (!scpi.get_dfind_character_calibration(dfind_character_calibration)) {
            return false;
        }
        value = dfind_character_calibration ? "on" : "off";
        return true;
    }

    /**
     * @brief set_angle_of_dfind_calibration
     * @remarks [ALEPh:]CALibration:DFINd:CHARacter:ANGLe <value>
     */
    bool set_calibration_dfind_character_angle(ScpiExtension &scpi, const std::string &parameter) {
        return scpi.set_angle_of_dfind_calibration(std::stoi(parameter));
    }
    /**
     * @brief get_angle_of_dfind_calibration
     * @remarks [ALEPh:]CALibration:DFINd:CHARacter:ANGLe?
     */
    bool get_calibration_dfind_character_angle(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        int16_t dfind_character_angle = 0;
        if (!scpi.get_angle_of_dfind_calibration(dfind_character_angle)) {
            return false;
        }
        value = std::to_string(dfind_character_angle);
        return true;
    }

    /**
     * @brief set_channel_calibration
     * @remarks [ALEPh:]CALibration:CHANnel <ON|OFF>
     */
    bool set_calibration_channel(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_channel_calibrations(true);
        } else if (parameter == "off") {
            return scpi.set_channel_calibrations(false);
        }
        return false;
    }
    /**
     * @brief get_channel_calibration
     * @remarks [ALEPh:]CALibration:CHANnel?
     */
    bool get_calibration_channel(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool channel_calibration = false;
        if (!scpi.get_channel_calibrations(channel_calibration)) {
            return false;
        }
        value = channel_calibration ? "on" : "off";
        return true;
    }

    /**
     * @brief set_device_gps_enable
     * @remarks [ALEPh:]DEVice:GPS:ENABle <ON|OFF>
     */
    bool set_device_gps_enable(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_device_gps_enable(true);
        } else if (parameter == "off") {
            return scpi.set_device_gps_enable(false);
        }
        return false;
    }
    /**
     * @brief get_device_gps_enable
     * @remarks [ALEPh:]DEVice:GPS:ENABle?
     */
    bool get_device_gps_enable(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool device_gps_enable = false;
        if (!scpi.get_device_gps_enable(device_gps_enable)) {
            return false;
        }
        value = device_gps_enable ? "on" : "off";
        return true;
    }

    /**
     * @brief set_device_compass_enable
     * @remarks [ALEPh:]DEVice:COMPass:ENABle <ON|OFF>
     */
    bool set_device_compass_enable(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_device_compass_enable(true);
        } else if (parameter == "off") {
            return scpi.set_device_compass_enable(false);
        }
        return false;
    }
    /**
     * @brief get_device_compass_enable
     * @remarks [ALEPh:]DEVice:COMPass:ENABle?
     */
    bool get_device_compass_enable(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool device_compass_enable = false;
        if (!scpi.get_device_compass_enable(device_compass_enable)) {
            return false;
        }
        value = device_compass_enable ? "on" : "off";
        return true;
    }

    /**
     * @brief set_device_power_enable
     * @remarks [ALEPh:]DEVice:POWer:ENABle <ON|OFF>
     */
    bool set_device_power_enable(ScpiExtension &scpi, const std::string &parameter) {
        if (parameter == "on") {
            return scpi.set_device_power_enable(true);
        } else if (parameter == "off") {
            return scpi.set_device_power_enable(false);
        }
        return false;
    }
    /**
     * @brief get_device_power_enable
     * @remarks [ALEPh:]DEVice:POWer:ENABle?
     */
    bool get_device_power_enable(ScpiExtension &scpi, const std::string &pararmeter, std::string &value) {
        bool device_power_enable = false;
        if (!scpi.get_device_power_enable(device_power_enable)) {
            return false;
        }
        value = device_power_enable ? "on" : "off";
        return true;
    }
}