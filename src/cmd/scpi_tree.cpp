#include "scpi_tree.h"
#include "scpi_handler.h"

namespace cmd {
    // create sub tree of root
    static bool create_scpi_sub_tree(ScpiNode *root, ScpiExtension &scpi) {
        // TRANsmission node
        auto transmission_node = new ScpiNode("transmission", scpi, nullptr, nullptr);
        // transmission_node->add(new ScpiNode("tcp", scpi, set_transmission_tcp, nullptr));
        transmission_node->add(new ScpiNode("udp", scpi, set_transmission_udp, nullptr));
        transmission_node->add(new ScpiNode("clear", scpi, set_transmission_clear, nullptr));
        transmission_node->add(new ScpiNode("media", scpi, set_transmission_media, nullptr));
        root->add(transmission_node);

        // SYSTem node
        auto system_node = new ScpiNode("system", scpi, nullptr, nullptr);
        system_node->add(new ScpiNode("information", scpi, nullptr, get_system_info));
        system_node->add(new ScpiNode("version", scpi, nullptr, get_system_version));
        auto system_radio_node = new ScpiNode("radio", scpi, nullptr, nullptr);
        system_radio_node->add(new ScpiNode("information", scpi, nullptr, get_system_radio_info));
        system_node->add(system_radio_node);
        root->add(system_node);

        // FREQuency node
        auto frequency_node = new ScpiNode("frequency", scpi, set_frequency, get_frequency);
        frequency_node->add(new ScpiNode("mode", scpi, set_frequency_mode, get_frequency_mode));
        frequency_node->add(new ScpiNode("start", scpi, set_frequency_start, get_frequency_start));
        frequency_node->add(new ScpiNode("stop", scpi, set_frequency_stop, get_frequency_stop));
        frequency_node->add(new ScpiNode("step", scpi, set_frequency_step, get_frequency_step));
        frequency_node->add(new ScpiNode("span", scpi, set_span, get_span));
        root->add(frequency_node);

        // BANDwidth node
        auto bandwidth_node = new ScpiNode("bandwidth", scpi, set_bandwidth, get_bandwidth);
        root->add(bandwidth_node);

        // ATTenutation node
        auto attenuation_node = new ScpiNode("attenuation", scpi, set_attenuation, get_attenuation);
        attenuation_node->add(new ScpiNode("automation", scpi, set_attenuation_auto, get_attenuation_auto));
        auto attenuation_rf_node = new ScpiNode("rf", scpi, nullptr, nullptr);
        attenuation_rf_node->add(new ScpiNode("mode", scpi, set_attenuation_radio_frequency_mode, get_attenuation_radio_frequency_mode));
        attenuation_node->add(attenuation_rf_node);
        root->add(attenuation_node);

        // CALCulation node
        auto calculation_node = new ScpiNode("calculation", scpi, nullptr, nullptr);
        calculation_node->add(new ScpiNode("sbw", scpi, nullptr, get_calculation_sbw));
        auto rbw_node = new ScpiNode("rbw", scpi, set_calculation_rbw, get_calculation_rbw);
        rbw_node->add(new ScpiNode("automation", scpi, set_calculation_rbw_auto, get_calculation_rbw_auto));
        calculation_node->add(rbw_node);
        auto pscan_node = new ScpiNode("pscan", scpi, nullptr, nullptr);
        auto pscan_bandwidth_node = new ScpiNode("bandwidth", scpi, set_calculation_pscan_bandwidth, get_calculation_pscan_bandwidth);
        pscan_bandwidth_node->add(new ScpiNode("automation", scpi, set_calculation_pscan_bandwidth_auto, get_calculation_pscan_bandwidth_auto));
        pscan_node->add(pscan_bandwidth_node);
        auto pscan_step_node = new ScpiNode("step", scpi, nullptr, nullptr);
        pscan_step_node->add(new ScpiNode("automation", scpi, set_calculation_pscan_step_auto, get_calculation_pscan_step_auto));
        pscan_node->add(pscan_step_node);
        pscan_node->add(new ScpiNode("fast", scpi, set_calculation_pscan_fast, get_calculation_pscan_fast));
        calculation_node->add(pscan_node);
        root->add(calculation_node);

        // DEModulation node
        auto demodulation_node = new ScpiNode("demodulation", scpi, set_demodulation, get_demodulation);
        demodulation_node->add(new ScpiNode("bandwidth", scpi, set_demodulation_bandwidth, get_demodulation_bandwidth));
        root->add(demodulation_node);

        // MEASure node
        auto measure_node = new ScpiNode("measure", scpi, nullptr, nullptr);
        measure_node->add(new ScpiNode("squelch", scpi, set_measure_squelch, get_measure_squelch));
        measure_node->add(new ScpiNode("threshold", scpi, set_measure_threshold, get_measure_threshold));
        measure_node->add(new ScpiNode("dwell", scpi, set_measure_dwell_time, get_measure_dwell_time));
        measure_node->add(new ScpiNode("time", scpi, set_measure_time, get_measure_time));
        measure_node->add(new ScpiNode("detection", scpi, set_measure_detection, get_measure_detection));
        measure_node->add(new ScpiNode("demodulation", scpi, set_measure_demodulation, get_measure_demodulation));
        auto measure_bandwidth_node = new ScpiNode("bandwidth", scpi, nullptr, nullptr);
        measure_bandwidth_node->add(new ScpiNode("xdb", scpi, set_measure_bandwidth_xdb, get_measure_bandwidth_xdb));
        measure_bandwidth_node->add(new ScpiNode("beta", scpi, set_measure_bandwidth_beta, get_measure_bandwidth_beta));
        measure_node->add(measure_bandwidth_node);
        auto measure_dfind_node = new ScpiNode("dfind", scpi, nullptr, nullptr);
        measure_dfind_node->add(new ScpiNode("mode", scpi, set_measure_dfind_mode, get_measure_dfind_mode));
        measure_dfind_node->add(new ScpiNode("time", scpi, set_measure_dfind_average_time, get_measure_dfind_average_time));
        measure_dfind_node->add(new ScpiNode("threshold", scpi, set_measure_dfind_level_threshold, get_measure_dfind_level_threshold));
        measure_dfind_node->add(new ScpiNode("quality", scpi, set_measure_dfind_quality_threshold, get_measure_dfind_quality_threshold));
        measure_dfind_node->add(new ScpiNode("bandwidth", scpi, set_measure_dfind_bandwidth, get_measure_dfind_bandwidth));
        measure_dfind_node->add(new ScpiNode("rbw", scpi, set_measure_dfind_rbw, get_measure_dfind_rbw));
        auto measure_dfind_spectrum_node = new ScpiNode("spectrum", scpi, nullptr, nullptr);
        measure_dfind_spectrum_node->add(new ScpiNode("output", scpi, set_measure_dfind_spectrum_output, get_measure_dfind_spectrum_output));
        measure_dfind_node->add(measure_dfind_spectrum_node);
        measure_node->add(measure_dfind_node);
        auto measure_signal_node = new ScpiNode("signal", scpi, set_measure_signal, get_measure_signal);
        auto measure_signal_threshold_node = new ScpiNode("threshold", scpi, set_measure_signal_threshold, get_measure_signal_threshold);
        measure_signal_threshold_node->add(new ScpiNode("automation", scpi, set_measure_signal_threshold_auto, get_measure_signal_threshold_auto));
        measure_signal_threshold_node->add(new ScpiNode("tolerance", scpi, set_measure_signal_threshold_tolerance, get_measure_signal_threshold_tolerance));
        measure_signal_node->add(measure_signal_threshold_node);
        auto measure_signal_bandwdith_node = new ScpiNode("bandwidth", scpi, nullptr, nullptr);
        measure_signal_bandwdith_node->add(new ScpiNode("concatenation", scpi, set_measure_signal_bandwidth_concatenation, get_measure_signal_bandwidth_concatenation));
        measure_signal_bandwdith_node->add(new ScpiNode("minimum", scpi, set_measure_signal_bandwidth_minimum, get_measure_signal_bandwidth_minimum));
        measure_signal_bandwdith_node->add(new ScpiNode("maximum", scpi, set_measure_signal_bandwidth_maximum, get_measure_signal_bandwidth_maximum));
        measure_signal_node->add(measure_signal_bandwdith_node);
        measure_node->add(measure_signal_node);
        root->add(measure_node);

        // MSCan node
        auto mscan_node = new ScpiNode("mscan", scpi, nullptr, nullptr);
        mscan_node->add(new ScpiNode("count", scpi, set_mscan_count, get_mscan_count));
        mscan_node->add(new ScpiNode("content", scpi, set_mscan_content, get_mscan_content));
        root->add(mscan_node);

        // MPSCan node
        auto mpscan_node = new ScpiNode("mpscan", scpi, nullptr, nullptr);
        mpscan_node->add(new ScpiNode("count", scpi, set_mpscan_count, get_mpscan_count));
        mpscan_node->add(new ScpiNode("content", scpi, set_mpscan_content, get_mpscan_content));
        root->add(mpscan_node);

        // DDC node
        auto ddc_node = new ScpiNode("ddc", scpi, nullptr, nullptr);
        ddc_node->add(new ScpiNode("count", scpi, set_ddc_count, get_ddc_count));
        ddc_node->add(new ScpiNode("content", scpi, set_ddc_content, get_ddc_content));
        root->add(ddc_node);

        // ANTenna node
        auto antenna_node = new ScpiNode("antenna", scpi, nullptr, nullptr);
        antenna_node->add(new ScpiNode("id", scpi, nullptr, get_antenna_id));
        antenna_node->add(new ScpiNode("append", scpi, set_antenna_append, nullptr));
        antenna_node->add(new ScpiNode("remove", scpi, set_antenna_remove, nullptr));
        antenna_node->add(new ScpiNode("information", scpi, nullptr, get_antenna_info));
        auto antenna_select_node = new ScpiNode("select", scpi, set_antenna_select, get_antenna_select);
        antenna_select_node->add(new ScpiNode("automation", scpi, set_antenna_select_auto, get_antenna_select_auto));
        antenna_select_node->add(new ScpiNode("polarization", scpi, set_antenna_select_polarization, get_antenna_select_polarization));
        antenna_node->add(antenna_select_node);
        root->add(antenna_node);

        // CALibration node
        auto calibration_node = new ScpiNode("calibration", scpi, nullptr, nullptr);
        auto calibration_level_node = new ScpiNode("level", scpi, set_calibration_level, get_calibration_level);
        calibration_level_node->add(new ScpiNode("value", scpi, set_calibration_level_value, get_calibration_level_value));
        calibration_node->add(calibration_level_node);
        calibration_node->add(new ScpiNode("spectrum", scpi, set_calibration_spectrum, get_calibration_spectrum));
        auto calibration_dfind_node = new ScpiNode("dfind", scpi, nullptr, nullptr);
        auto calibration_dfind_character_node = new ScpiNode("character", scpi, set_calibration_dfind_character, get_calibration_dfind_character);
        calibration_dfind_character_node->add(new ScpiNode("angle", scpi, set_calibration_dfind_character_angle, get_calibration_dfind_character_angle));
        calibration_dfind_node->add(calibration_dfind_character_node);
        calibration_node->add(calibration_dfind_node);
        calibration_node->add(new ScpiNode("channel", scpi, set_calibration_channel, get_calibration_channel));
        root->add(calibration_node);

        // DEVice node
        auto device_node = new ScpiNode("device", scpi, nullptr, nullptr);
        auto gps_node = new ScpiNode("gps", scpi, nullptr, nullptr);
        gps_node->add(new ScpiNode("enable", scpi, set_device_gps_enable, get_device_gps_enable));
        device_node->add(gps_node);
        auto compass_node = new ScpiNode("compass", scpi, nullptr, nullptr);
        compass_node->add(new ScpiNode("enable", scpi, set_device_compass_enable, get_device_compass_enable));
        device_node->add(compass_node);
        auto power_node = new ScpiNode("power", scpi, nullptr, nullptr);
        power_node->add(new ScpiNode("enable", scpi, set_device_power_enable, get_device_power_enable));
        device_node->add(power_node);
        root->add(device_node);

        return true;
    }

    // delete sub tree of root
    static bool destroy_scpi_sub_tree(ScpiNode *root) {
        for (auto child : root->get_children()) {
            destroy_scpi_sub_tree(child);
            delete child;
        }
        return root->clear();
    }

    ScpiTree::ScpiTree(const std::string &name, ScpiExtension &scpi)
        : ScpiNode(name, scpi, nullptr, nullptr),
          __created(false) {
    }

    ScpiTree::~ScpiTree() {
        destroy();
    }

    void ScpiTree::create() {
        if (__created) {
            return;
        }
        __created = create_scpi_sub_tree(this, __scpi);
    }

    void ScpiTree ::destroy() {
        if (!__created) {
            return;
        }
        if (destroy_scpi_sub_tree(this)) {
            __created = false;
        }
    }

    bool ScpiTree::add(ScpiNode *child) {
        if (!child) {
            return false;
        }

        auto root_keywords = get_short_keywords();
        auto child_keywords = child->get_short_keywords();
        if (child_keywords != root_keywords) {
            return ScpiNode::add(child);
        }

        return false;
    }

    bool ScpiTree::remove(const std::string &keywords) {
        if (keywords.empty()) {
            return false;
        }

        auto root_keywords = get_short_keywords();
        auto temp_keywords = keywords;
        temp_keywords = temp_keywords.length() > root_keywords.length() ? temp_keywords.substr(0, root_keywords.length()) : temp_keywords;
        if (temp_keywords != root_keywords) {
            return ScpiNode::remove(keywords);
        }

        return false;
    }

    bool ScpiTree::parse(const std::string &command, std::string &value) {
        if (command.empty()) {
            return false;
        }

        auto temp_command = command;
        auto root_keywords = get_short_keywords();
        auto colon_mark_index = temp_command.find_first_of(':');
        auto first_keywords = temp_command.substr(0, colon_mark_index);
        first_keywords = first_keywords.length() > root_keywords.length() ? first_keywords.substr(0, root_keywords.length()) : first_keywords;
        if (first_keywords == root_keywords) {
            temp_command.erase(0, colon_mark_index + 1);
        }

        return ScpiNode::parse(temp_command, value);
    }
}