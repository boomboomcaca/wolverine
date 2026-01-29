/**
 * @file proto_enum.h
 * @author Chen Peng
 * @brief Enumeration types for protocol.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef BLL_PROTO_ENUM_H__
#define BLL_PROTO_ENUM_H__

#include <string>
#include <unordered_map>

namespace bll {
    enum class Range {
        Minimum = 0,
        Maximum
    };
    inline const std::unordered_map<std::string, Range> range_map = {
        {"minimum", Range::Minimum},
        {"min", Range::Minimum}, // short for "minimum"
        {"maximum", Range::Maximum},
        {"max", Range::Maximum} // short for "maximum"
    };

    enum class FrequencyMode {
        Fixed = 0,
        FScan,
        MScan,
        PScan,
        MPScan,
        DFScan,
        DDC
    };
    inline const std::unordered_map<std::string, FrequencyMode> frequency_mode_map = {
        {"fixed", FrequencyMode::Fixed},
        {"fix", FrequencyMode::Fixed}, // short for "fixed"
        {"fscan", FrequencyMode::FScan},
        {"fsc", FrequencyMode::FScan}, // short for "fscan"
        {"pscan", FrequencyMode::PScan},
        {"psc", FrequencyMode::PScan}, // short for "pscan"
        {"mpscan", FrequencyMode::MPScan},
        {"mpsc", FrequencyMode::MPScan}, // short for "mpscan"
        {"mscan", FrequencyMode::MScan},
        {"msc", FrequencyMode::MScan}, // short for "mscan"
        {"dfscan", FrequencyMode::DFScan},
        {"dfsc", FrequencyMode::DFScan}, // short for "dfscan"
        {"ddc", FrequencyMode::DDC}};

    enum class RadioFrequencyMode {
        Normal = 0,
        LowNoise,
        LowDistort,
    };
    inline const std::unordered_map<std::string, RadioFrequencyMode> radio_frequency_mode_map = {
        {"normal", RadioFrequencyMode::Normal},
        {"norm", RadioFrequencyMode::Normal}, // short for "normal"
        {"lownoise", RadioFrequencyMode::LowNoise},
        {"lown", RadioFrequencyMode::LowNoise}, // short for "lownoise"
        {"lowdistort", RadioFrequencyMode::LowDistort},
        {"lowd", RadioFrequencyMode::LowDistort} // short for "lowdistort"
    };

    enum class MeasureMode {
        XdB = 0,
        Beta
    };
    inline const std::unordered_map<std::string, MeasureMode> measure_mode_map = {
        {"xdb", MeasureMode::XdB},
        {"beta", MeasureMode::Beta},
        {"bet", MeasureMode::Beta} // short for "beta"
    };

    enum class Detection {
        Fast = 0,
        Peak,
        Average,
        Valley,
        RMS
    };
    inline const std::unordered_map<std::string, Detection> detection_map = {
        {"fast", Detection::Fast},
        {"peak", Detection::Peak},
        {"average", Detection::Average},
        {"aver", Detection::Average}, // short for "average"
        {"valley", Detection::Valley},
        {"vall", Detection::Valley}, // short for "valley
        {"rms", Detection::RMS}};

    enum class Demodulation {
        AM = 0,
        FM,
        PM,
        CW,
        LSB,
        USB,
        PULSE,
        IQ
    };
    inline const std::unordered_map<std::string, Demodulation> demodulation_map = {
        {"am", Demodulation::AM},
        {"fm", Demodulation::FM},
        {"pm", Demodulation::PM},
        {"cw", Demodulation::CW},
        {"lsb", Demodulation::LSB},
        {"usb", Demodulation::USB},
        {"pulse", Demodulation::PULSE},
        {"puls", Demodulation::PULSE}, // short for "pulse"
        {"iq", Demodulation::IQ}};

    enum class AudioFormat : uint16_t {
        None = 0,
        PCM,
        GSM610,
    };
    inline const std::unordered_map<std::string, AudioFormat> audio_format_map = {
        {"none", AudioFormat::None},
        {"non", AudioFormat::None}, // short for "none"
        {"pcm", AudioFormat::PCM},
        {"gsm610", AudioFormat::GSM610},
        {"gsm", AudioFormat::GSM610} // short for "gsm610"
    };

    enum class DFindMode {
        Normal = 0,
        Feebleness,
        Gate
    };
    inline const std::unordered_map<std::string, DFindMode> dfind_mode_map = {
        {"normal", DFindMode::Normal},
        {"norm", DFindMode::Normal}, // short for "normal"
        {"feebleness", DFindMode::Feebleness},
        {"feeb", DFindMode::Feebleness}, // short for "feebleness"
        {"gate", DFindMode::Gate},
        {"gat", DFindMode::Gate} // short for "gate"
    };

    enum class DFindMethod {
        CCI,
        SSE,
    };
    inline const std::unordered_map<std::string, DFindMethod> dfind_system_map = {
        {"cci", DFindMethod::CCI},
        {"sse", DFindMethod::SSE}};

    enum class Polarization {
        Horizontal = 0,
        Vertical,
        Circular // no matter whether it is left or right circular
    };
    inline const std::unordered_map<std::string, Polarization> polarization_map = {
        {"horizontal", Polarization::Horizontal},
        {"hor", Polarization::Horizontal}, // short for "horizontal"
        {"vertical", Polarization::Vertical},
        {"vert", Polarization::Vertical}, // short for "vertical"
        {"circular", Polarization::Circular},
        {"circ", Polarization::Circular} // short for "circular"
    };

    enum class MediaType : uint64_t {
        None = 0,
        IQ = 1,                // frequency mode: fixed, mscan, fscan
        Level = IQ << 1,       // frequency mode: fixed, mscan, fscan
        Spectrum = Level << 1, // frequency mode: fixed, mscan, fscan
        Audio = Spectrum << 1, // frequency mode: fixed, mscan, fscan
        ITU = Audio << 1,      // frequency mode: fixed, mscan, fscan
        Scan = ITU << 1,       // frequency mode: mscan, fscan, pscan, mpscan
        TDOA = Scan << 1,      // frequency mode: fixed
        DFind = TDOA << 1,     // frequency mode: fixed
        DFPan = DFind << 1,    // frequency mode: fixed
        DFScan = DFPan << 1,   // frequency mode: dfscan
        SSE = DFScan << 1,     // frequency mode: fixed
        GPS = SSE << 1,        // streamed data
        Compass = GPS << 1,    // streamed data
        Power = Compass << 1   // streamed data
    };

    inline MediaType operator|(MediaType lhs, MediaType rhs) {
        return static_cast<MediaType>(static_cast<uint64_t>(lhs) | static_cast<uint64_t>(rhs));
    }

    inline MediaType operator&(MediaType lhs, MediaType rhs) {
        return static_cast<MediaType>(static_cast<uint64_t>(lhs) & static_cast<uint64_t>(rhs));
    }

    inline MediaType operator~(MediaType lhs) {
        return static_cast<MediaType>(~static_cast<uint64_t>(lhs));
    }

    inline MediaType operator^(MediaType lhs, MediaType rhs) {
        return static_cast<MediaType>(static_cast<uint64_t>(lhs) ^ static_cast<uint64_t>(rhs));
    }

    inline MediaType operator>>(MediaType lhs, int rhs) {
        return static_cast<MediaType>(static_cast<uint64_t>(lhs) >> rhs);
    }

    inline MediaType operator<<(MediaType lhs, int rhs) {
        return static_cast<MediaType>(static_cast<uint64_t>(lhs) << rhs);
    }

    inline MediaType operator|=(MediaType &lhs, MediaType rhs) {
        lhs = static_cast<MediaType>(static_cast<uint64_t>(lhs) | static_cast<uint64_t>(rhs));
        return lhs;
    }

    inline MediaType operator&=(MediaType &lhs, MediaType rhs) {
        lhs = static_cast<MediaType>(static_cast<uint64_t>(lhs) & static_cast<uint64_t>(rhs));
        return lhs;
    }

    inline MediaType operator~(MediaType &lhs) {
        lhs = static_cast<MediaType>(~static_cast<uint64_t>(lhs));
        return lhs;
    }

    inline MediaType operator^=(MediaType &lhs, MediaType rhs) {
        lhs = static_cast<MediaType>(static_cast<uint64_t>(lhs) ^ static_cast<uint64_t>(rhs));
        return lhs;
    }

    inline MediaType operator>>=(MediaType &lhs, int rhs) {
        lhs = static_cast<MediaType>(static_cast<uint64_t>(lhs) >> rhs);
        return lhs;
    }

    inline MediaType operator<<=(MediaType &lhs, int rhs) {
        lhs = static_cast<MediaType>(static_cast<uint64_t>(lhs) << rhs);
        return lhs;
    }

    inline bool operator!(MediaType lhs) {
        return static_cast<uint64_t>(lhs) == 0;
    }

    inline bool operator==(MediaType lhs, MediaType rhs) {
        return static_cast<uint64_t>(lhs) == static_cast<uint64_t>(rhs);
    }

    inline bool operator!=(MediaType lhs, MediaType rhs) {
        return static_cast<uint64_t>(lhs) != static_cast<uint64_t>(rhs);
    }

    inline bool operator<(MediaType lhs, MediaType rhs) {
        return static_cast<uint64_t>(lhs) < static_cast<uint64_t>(rhs);
    }

    inline bool operator>(MediaType lhs, MediaType rhs) {
        return static_cast<uint64_t>(lhs) > static_cast<uint64_t>(rhs);
    }

    inline bool operator<=(MediaType lhs, MediaType rhs) {
        return static_cast<uint64_t>(lhs) <= static_cast<uint64_t>(rhs);
    }

    inline bool operator>=(MediaType lhs, MediaType rhs) {
        return static_cast<uint64_t>(lhs) >= static_cast<uint64_t>(rhs);
    }

    inline const std::unordered_map<std::string, MediaType> media_type_map = {
        {"none", MediaType::None},
        {"non", MediaType::None}, // short for "none"
        {"iq", MediaType::IQ},
        {"level", MediaType::Level},
        {"lev", MediaType::Level}, // short for "level"
        {"spectrum", MediaType::Spectrum},
        {"spec", MediaType::Spectrum}, // short for "spectrum"
        {"audio", MediaType::Audio},
        {"aud", MediaType::Audio}, // short for "audio"
        {"itu", MediaType::ITU},
        {"scan", MediaType::Scan},
        {"tdoa", MediaType::TDOA},
        {"tdo", MediaType::TDOA}, // short for "tdoa"
        {"dfind", MediaType::DFind},
        {"dfin", MediaType::DFind}, // short for "dfind"
        {"dfpan", MediaType::DFPan},
        {"dfp", MediaType::DFPan}, // short for "dfpan"
        {"dfscan", MediaType::DFScan},
        {"dfsc", MediaType::DFScan}, // short for "dfscan"
        {"sse", MediaType::SSE},
        {"gps", MediaType::GPS},
        {"compass", MediaType::Compass},
        {"comp", MediaType::Compass} // short for "compass"
    };

    enum class Transmission {
        IF,      // data: IQ, TDOA
        Audio,   // data: Audio
        Measure, // data: Level, Spectrum, ITU,DFind,DFPan, SSE
        Scan,    // data: Scan,DFScan
        DDC,     // data from ddc channel: IQ, Audio, Level, Spectrum, ITU, DFind, DFPan
        Device   // data: GPS, Compass
    };
    inline const std::unordered_map<std::string, Transmission> transmission_map = {
        {"if", Transmission::IF},
        {"audio", Transmission::Audio},
        {"aud", Transmission::Audio}, // short for "audio"
        {"measure", Transmission::Measure},
        {"meas", Transmission::Measure}, // short for "measure"
        {"scan", Transmission::Scan},
        {"ddc", Transmission::DDC},
        {"device", Transmission::Device},
        {"dev", Transmission::Device} // short for "device"
    };
}

#endif