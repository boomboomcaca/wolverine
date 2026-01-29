/**
 * @file scpi_handler.h
 * @author Chen Peng
 * @brief SCPI handler implementations (functions) for all the commands.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CMD_SCPI_HANDLER_H__
#define CMD_SCPI_HANDLER_H__

#include "bll/scpi_extension.h"

using namespace bll;

namespace cmd {
    // /**
    //  * @brief attach_port
    //  * @remarks [ALEPh:]TRANsmission:TCP <trans1[,trans2[...]]>
    //  */
    // bool set_transmission_tcp(ScpiExtension &scpi, const std::string &parameter);

    /**
     * @brief attach_port
     * @remarks [ALEPh:]TRANsmission:UDP <ip>,<port>,<trans1,[trans2[...]]>
     */
    bool set_transmission_udp(ScpiExtension &scpi, const std::string &parameter);

    /**
     * @brief attach_port
     * @remarks [ALEPh:]TRANsmission:CLEar <trans1[,trans2[...]]>
     */
    bool set_transmission_clear(ScpiExtension &scpi, const std::string &parameter);

    /**
     * @brief set_media
     * @remarks [ALEPh:]TRANsmission:MEDia <media1[,media2[...]]>
     */
    bool set_transmission_media(ScpiExtension &scpi, const std::string &parameter);

    /**
     * @brief get_system_info
     * @remarks [ALEPh:]SYSTem:INFormation?
     */
    bool get_system_info(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief get_system_version
     * @remarks [ALEPh:]SYSTem:VERSion?
     */
    bool get_system_version(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief get_system_radio_info
     * @remarks [ALEPh:]SYSTem:RADio:INFormation?
     */
    bool get_system_radio_info(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_frequency
     * @remarks [ALEPh:]FREQuency <numeric>
     */
    bool set_frequency(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_frequency
     * @remarks [ALEPh:]FREQuency? [MINimum|MAXimum]
     */
    bool get_frequency(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_frequency_mode
     * @remarks [ALEPh:]FREQuency:MODe <FIXed|FSCan|MSCan|PSCan|MPSCan|DFSCan>
     */
    bool set_frequency_mode(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_frequency_mode
     * @remarks [ALEPh:]FREQuency:MODe?
     */
    bool get_frequency_mode(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_start_frequency
     * @remarks [ALEPh:]FREQuency:STARt <numeric>
     */
    bool set_frequency_start(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_start_frequency
     * @remarks [ALEPh:]FREQuency:STARt?
     */
    bool get_frequency_start(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_stop_frequency
     * @remarks [ALEPh:]FREQuency:STOP <numeric>
     */
    bool set_frequency_stop(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_stop_frequency
     * @remarks [ALEPh:]FREQuency:STOP?
     */
    bool get_frequency_stop(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_step_frequency
     * @remarks [ALEPh:]FREQuency:STEP <numeric>
     */
    bool set_frequency_step(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_step_frequency
     * @remarks [ALEPh:]FREQuency:STEP?
     */
    bool get_frequency_step(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_span
     * @remarks [ALEPh:]FREQuency:SPAN <numeric>
     */
    bool set_span(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_span
     * @remarks [ALEPh:]FREQuency:SPAN? [MINimum|MAXimum]
     */
    bool get_span(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_bandwidth
     * @remarks [ALEPh:]BANDwidth <numeric>
     */
    bool set_bandwidth(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_bandwidth
     * @remarks [ALEPh:]BANDwidth? [MINimum|MAXimum]
     */
    bool get_bandwidth(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_attenuation
     * @remarks [ALEPh:]ATTenuation <numeric>
     */
    bool set_attenuation(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_attenuation
     * @remarks [ALEPh:]ATTenuation? [MINimum|MAXimum]
     */
    bool get_attenuation(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_agc
     * @remarks [ALEPh:]ATTenuation:AUTomation <ON|OFF>
     */
    bool set_attenuation_auto(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_agc
     * @remarks [ALEPh:]ATTenuation:AUTomation?
     */
    bool get_attenuation_auto(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_radio_frequency_mode
     * @remarks [ALEPh:]ATTenuation:RF:MODe <ON|OFF>
     */
    bool set_attenuation_radio_frequency_mode(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_radio_frequenc_mode
     * @remarks [ALEPh:]ATTenuation:RF:MODe?
     */
    bool get_attenuation_radio_frequency_mode(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief get_calculation_sbw
     * @remarks [ALEPh:]CALCulation:SBW?
     */
    bool get_calculation_sbw(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_rbw
     * @remarks [ALEPh:]CALCulation:RBW <numeric>
     */
    bool set_calculation_rbw(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_rbw
     * @remarks [ALEPh:]CALCulation:RBW?
     */
    bool get_calculation_rbw(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_arc
     * @remarks [ALEPh:]CALCulation:RBW:AUTomation <ON|OFF>
     */
    bool set_calculation_rbw_auto(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_arc
     * @remarks [ALEPh:]CALCulation:RBW:AUTomation?
     */
    bool get_calculation_rbw_auto(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_calculation_pscan_bandwidth
     * @remarks [ALEPh:]CALCulation:PSCan:BANDwidth <numeric>
     */
    bool set_calculation_pscan_bandwidth(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_calculation_pscan_bandwidth
     * @remarks [ALEPh:]CALCulation:PSCan:BANDwidth?
     */
    bool get_calculation_pscan_bandwidth(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_calculation_pscan_bandwidth_auto
     * @remarks [ALEPh:]CALCulation:PSCan:BANDwidth:AUTomation <ON|OFF>
     */
    bool set_calculation_pscan_bandwidth_auto(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_calculation_pscan_bandwidth_auto
     * @remarks [ALEPh:]CALCulation:PSCan:BANDwidth:AUTomation?
     */
    bool get_calculation_pscan_bandwidth_auto(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_calculation_pscan_step_auto
     * @remarks [ALEPh:]CALCulation:PSCan:STEP:AUTomation <ON|OFF>
     */
    bool set_calculation_pscan_step_auto(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_calculation_pscan_step_auto
     * @remarks [ALEPh:]CALCulation:PSCan:STEP:AUTomation?
     */
    bool get_calculation_pscan_step_auto(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_calculation_pscan_fast
     * @remarks [ALEPh:]CALCulation:PSCan:FAST <ON|OFF>
     */
    bool set_calculation_pscan_fast(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_calculation_pscan_fast
     * @remarks [ALEPh:]CALCulation:PSCan:FAST?
     */
    bool get_calculation_pscan_fast(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_demodulation
     * @remarks [ALEPh:]DEModulation <AM|FM|PM|CW|LSB|USB|PULSe|IQ>
     */
    bool set_demodulation(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_demodulation
     * @remarks [ALEPh:]DEModulation?
     */
    bool get_demodulation(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_demodulation_bandwidth
     * @remarks [ALEPh:]DEModulation:BANDwidth <numeric>
     */
    bool set_demodulation_bandwidth(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_demodulation_bandwidth
     * @remarks [ALEPh:]DEModulation:BANDwidth?
     */
    bool get_demodulation_bandwidth(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_squelch
     * @remarks [ALEPh:]MEASure:SQUelch <ON|OFF>
     */
    bool set_measure_squelch(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_squelch
     * @remarks [ALEPh:]MEASure:SQUelch?
     */
    bool get_measure_squelch(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_threshold
     * @remarks [ALEPh:]MEASure:THReshold <numeric>
     */
    bool set_measure_threshold(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_threshold
     * @remarks [ALEPh:]MEASure:THReshold?
     */
    bool get_measure_threshold(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_dwell_time
     * @remarks [ALEPh:]MEASure:DWELl <numeric>
     */
    bool set_measure_dwell_time(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_dwell_time
     * @remarks [ALEPh:]MEASure:DWELl?
     */
    bool get_measure_dwell_time(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_time
     * @remarks [ALEPh:]MEASure:TIMe <numeric>
     */
    bool set_measure_time(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_time
     * @remarks [ALEPh:]MEASure:TIMe?
     */
    bool get_measure_time(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_detection
     * @remarks [ALEPh:]MEASure:DETection <FAST|PEAK|AVERage|VALLey|RMS>
     */
    bool set_measure_detection(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_detection
     * @remarks [ALEPh:]MEASure:DETection?
     */
    bool get_measure_detection(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_measure_bandwidth_xdb
     * @remarks [ALEPh:]MEASure:BANDwidth:XDB <numeric>
     */
    bool set_measure_bandwidth_xdb(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_bandwidth_xdb
     * @remarks [ALEPh:]MEASure:BANDwidth:XDB?
     */
    bool get_measure_bandwidth_xdb(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_measure_bandwidth_beta
     * @remarks [ALEPh:]MEASure:BANDwidth:BETa <numeric>
     */
    bool set_measure_bandwidth_beta(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_bandwidth_beta
     * @remarks [ALEPh:]MEASure:BANDwidth:BETa?
     */
    bool get_measure_bandwidth_beta(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_measure_demodulation
     * @remarks [ALEPh:]MEASure:DEModulation <AM|FM|PM|CW|LSB|USB|PULSe|IQ>
     */
    bool set_measure_demodulation(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_demodulation
     * @remarks [ALEPh:]MEASure:DEModulation?
     */
    bool get_measure_demodulation(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    /**
     * @brief set_measure_dfind_mode
     * @remarks [ALEPh:]MEASure:DFINd:MODe <NORMal|FEEBleness|GATe>
     */
    bool set_measure_dfind_mode(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_dfind_mode
     * @remarks [ALEPh:]MEASure:DFINd:MODe?
     */
    bool get_measure_dfind_mode(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_dfind_average_time
     * @remarks [ALEPh:]MEASure:DFINd:TIMe <numeric>
     */
    bool set_measure_dfind_average_time(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measuere_dfind_average_time
     * @remarks [ALEPh:]MEASure:DFINd:TIMe?
     */
    bool get_measure_dfind_average_time(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_dfind_level_threshold
     * @remarks [ALEPh:]MEASure:DFINd:THReshold <numeric>
     */
    bool set_measure_dfind_level_threshold(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_dfind_level_threshold
     * @remarks [ALEPh:]MEASure:DFINd:THReshold?
     */
    bool get_measure_dfind_level_threshold(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_dfind_quality_threshold
     * @remarks [ALEPh:]MEASure:DFINd:QUALity <numeric>
     */
    bool set_measure_dfind_quality_threshold(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_dfind_quality_threshold
     * @remarks [ALEPh:]MEASure:DFINd:QUAlity?
     */
    bool get_measure_dfind_quality_threshold(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_dfind_bandwidth
     * @remarks [ALEPh:]MEASure:DFINd:BANDwidth <numeric>
     */
    bool set_measure_dfind_bandwidth(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_dfind_bandwidth
     * @remarks [ALEPh:]MEASure:DFINd:BANDwidth?
     */
    bool get_measure_dfind_bandwidth(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_dfind_rbw
     * @remarks [ALEPh:]MEASure:DFINd:RBW <numeric>
     */
    bool set_measure_dfind_rbw(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_dfind_rbw
     * @remarks [ALEPh:]MEASure:DFINd:RBW?
     */
    bool get_measure_dfind_rbw(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_dfind_spectrum_output
     * @remarks [ALEPh:]MEASure:DFINd:SPECtrum:OUTPut <numeric>
     */
    bool set_measure_dfind_spectrum_output(ScpiExtension &scpi, const std::string &parameter);

    /**
     * @brief get_measure_dfind_spectrum_output
     * @remarks [ALEPh:]MEASure:DFINd:SPECtrum:OUTPut?
     */
    bool get_measure_dfind_spectrum_output(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_signal
     * @remarks [ALEPh:]MEASure:SIGNal <ON|OFF>
     */
    bool set_measure_signal(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief set_measure_signal
     * @remarks [ALEPh:]MEASure:SIGNal?
     */
    bool get_measure_signal(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_signal_threshold
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold <numeric>
     */
    bool set_measure_signal_threshold(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_signal_threshold
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold?
     */
    bool get_measure_signal_threshold(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_signal_threshold_auto
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold:AUTomation <ON|OFF>
     */
    bool set_measure_signal_threshold_auto(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_signal_threshold_auto
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold:AUTomation?
     */
    bool get_measure_signal_threshold_auto(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_signal_threshold_tolerance
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold:TOLerance <numeric>
     */
    bool set_measure_signal_threshold_tolerance(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_signal_threshold_tolerance
     * @remarks [ALEPh:]MEASure:SIGNal:THReshold:TOLerance?
     */
    bool get_measure_signal_threshold_tolerance(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_signal_bandwidth_concatenation
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:CONCatenation <numeric>
     */
    bool set_measure_signal_bandwidth_concatenation(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_signal_bandwidth_concatenation
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:CONCatenation?
     */
    bool get_measure_signal_bandwidth_concatenation(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_signal_bandwidth_minimum
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:MINimum <numeric>
     */
    bool set_measure_signal_bandwidth_minimum(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_dfind_signal_banwidth_minimum
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:MInimum?
     */
    bool get_measure_signal_bandwidth_minimum(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_measure_signal_bandwidth_maximum
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:MAXimum <numeric>
     */
    bool set_measure_signal_bandwidth_maximum(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_measure_dfind_signal_banwidth_maximum
     * @remarks [ALEPh:]MEASure:SIGNal:BANDwidth:MAXimum?
     */
    bool get_measure_signal_bandwidth_maximum(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_mscan_count
     * @remarks [ALEPh:]MSCan:COUNt <numeric>
     */
    bool set_mscan_count(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_mscan_count
     * @remarks [ALEPh:]MSCan:COUNt?
     */
    bool get_mscan_count(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_mscan_content
     * @remarks [ALEPh:]MSCan:CONTent <index>,<frequency>,<bandwidth>,<AM|FM|PM|CW|LSB|USB|PULSe|IQ>
     */
    bool set_mscan_content(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_mscan_content
     * @remarks [ALEPh:]MSCan:CONTent? <index>
     */
    bool get_mscan_content(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_mpscan_count
     * @remarks [ALEPh:]MPSCan:COUNt <numeric>
     */
    bool set_mpscan_count(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_mpscan_count
     * @remarks [ALEPh:]MPSCan:COUNt?
     */
    bool get_mpscan_count(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_mpscan_content
     * @remarks [ALEPh:]MPSCan:CONTent <index>,<start_frequency>,<stop_frequency>,<step_frequency>
     */
    bool set_mpscan_content(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_mpscan_content
     * @remarks [ALEPh:]MPSCan:CONTent? <index>
     */
    bool get_mpscan_content(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_ddc_count
     * @remarks [ALEPh:]DDC:COUNt <numeric>
     */
    bool set_ddc_count(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_ddc_count
     * @remarks [ALEPh:]DDC:COUNt?
     */
    bool get_ddc_count(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_ddc_content
     * @remarks [ALEPh:]DDC:CONTent <index>,<frequency>,<bandwidth>,<AM|FM|PM|CW|LSB|USB|PULSe|IQ>,<ON|OFF>
     */
    bool set_ddc_content(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_ddc_content
     * @remarks [ALEPh:]DDC:CONTent? <index>
     */
    bool get_ddc_content(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief add_antenna
     * @remarks [ALEPh:]ANTenna:APPend <messagepacked_base64_antenna_string>
     */
    bool set_antenna_append(ScpiExtension &scpi, const std::string &parameter);

    /**
     * @brief remove_antenna
     * @remarks [ALEPh:]ANTenna:REMove <antennd_id_string>
     */
    bool set_antenna_remove(ScpiExtension &scpi, const std::string &parameter);

    /**
     * @brief get_antenna_id
     * @remarks [ALEPh:]ANTenna:ID?
     */
    bool get_antenna_id(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief get_antenna_info
     * @remarks [ALEPh:]ANTenna:INFormation? <id>
     */
    bool get_antenna_info(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief select_antenna
     * @remarks [ALEPh:]ANTenna:SELect <antennd_id_string>
     */
    bool set_antenna_select(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_selected_antenna
     * @remarks [ALEPh:]ANTenna:SELect?
     */
    bool get_antenna_select(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_aac
     * @remarks [ALEPh:]ANTenna:SElect:AUTomation <ON|OFF>
     */
    bool set_antenna_select_auto(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_aac
     * @remarks [ALEPh:]ANTenna:SELect:AUTomation?
     */
    bool get_antenna_select_auto(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_polarization
     * @remarks [ALEPh:]ANTenna:SELect:POLarization <HORizontal|VERTical>
     */
    bool set_antenna_select_polarization(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_polarization
     * @remarks [ALEPh:]ANTenna:SELect:POLarization?
     */
    bool get_antenna_select_polarization(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_level_calibration
     * @remarks [ALEPh:]CALibration:LEVel <ON|OFF>
     */
    bool set_calibration_level(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_level_calibration
     * @remarks [ALEPh:]CALibration:LEVel?
     */
    bool get_calibration_level(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_value_of_level_calibration
     * @remarks [ALEPh:]CALibration:LEVel:VALue <value>
     */
    bool set_calibration_level_value(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_value_of_level_calibration
     * @remarks [ALEPh:]CALibration:LEVel:VALue?
     */
    bool get_calibration_level_value(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_spectrum_calibration
     * @remarks [ALEPh:]CALibration:SPECtrum <ON|OFF>
     */
    bool set_calibration_spectrum(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_spectrum_calibration
     * @remarks [ALEPh:]CALibration:SPECtrum?
     */
    bool get_calibration_spectrum(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_dfind_character_calibration
     * @remarks [ALEPh:]CALibration:DFINd:CHARacter <ON|OFF>
     */
    bool set_calibration_dfind_character(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_dfind_character_calibration
     * @remarks [ALEPh:]CALibration:DFINd:CHARacter?
     */
    bool get_calibration_dfind_character(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_angle_of_dfind_calibration
     * @remarks [ALEPh:]CALibration:DFINd:CHARacter:ANGLe <value>
     */
    bool set_calibration_dfind_character_angle(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_angle_of_dfind_calibration
     * @remarks [ALEPh:]CALibration:DFINd:CHARacter:ANGLe?
     */
    bool get_calibration_dfind_character_angle(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_channel_calibration
     * @remarks [ALEPh:]CALibration:CHANnel <ON|OFF>
     */
    bool set_calibration_channel(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_channel_calibration
     * @remarks [ALEPh:]CALibration:CHANnel?
     */
    bool get_calibration_channel(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_device_gps_enable
     * @remarks [ALEPh:]DEVice:GPS:ENABle <ON|OFF>
     */
    bool set_device_gps_enable(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_device_gps_enable
     * @remarks [ALEPh:]DEVice:GPS:ENABle?
     */
    bool get_device_gps_enable(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_device_compass_enable
     * @remarks [ALEPh:]DEVice:COMPass:ENABle <ON|OFF>
     */
    bool set_device_compass_enable(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_device_compass_enable
     * @remarks [ALEPh:]DEVice:COMPass:ENABle?
     */
    bool get_device_compass_enable(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);

    /**
     * @brief set_device_power_enable
     * @remarks [ALEPh:]DEVice:POWer:ENABle <ON|OFF>
     */
    bool set_device_power_enable(ScpiExtension &scpi, const std::string &parameter);
    /**
     * @brief get_device_power_enable
     * @remarks [ALEPh:]DEVice:POWer:ENABle?
     */
    bool get_device_power_enable(ScpiExtension &scpi, const std::string &pararmeter, std::string &value);
}

#endif