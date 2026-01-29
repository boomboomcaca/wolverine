/**
 * @file common_enum.h
 * @author Chen Peng
 * @brief Enumerations used for general purpose.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef BLL_COMMON_ENUM_H__
#define BLL_COMMON_ENUM_H__

#include <cstdint>

namespace bll {
    enum class Window {
        None = -1,
        Blackman = 0,
        Hanning,
        Hamming,
        Rectangle,
    };

    enum class AntennaType {
        None = 0,
        Monitoring,
        DirectionFinding
    };

    enum class SamplingMode {
        None = -1,
        Single = 0,
        Continuous
    };

    enum class SamplingDataType {
        None = -1,
        IQ = 0,
        FFT
    };

    enum class SamplingDataTypeEx {
        None = -1,
        IQ = 0,
        RM_FFT,
        DF_FFT
    };

    enum class SamplingTriggerMode {
        None = -1,
        Monitoring = 0,
        MonitoringScan,
        TDOA,
        DirectionFinding,
    };

    enum class InnerDetection {
        Fast = -1,
        Peak = 0,
        Valley = 1,
        Average = 2
    };

    enum class AntennaMode {
        Passive = 0,
        Active
    };

    enum class DFindBaseline {
        Standard = 0, // aka hybrid baseline
        Short,
        Long
    };

    enum class CCIMethod : uint16_t {
        None = 0,
        CCI_1_5, // 1-channel receiver with 5-element array antennas
        CCI_1_7, // 1-channel receiver with 7-element array antennas
        CCI_1_9, // 1-channel receiver with 9-element array antennas
        CCI_2_5, // 2-channel receiver with 5-element array antennas
        CCI_2_7, // 2-channel receiver with 7-element array antannas
        CCI_2_9, // 2-channel receiver with 9-element array antennas
        CCI_3_9, // 3-channel receiver with 9-element array antennas
        CCI_5_5, // 5-channel receiver with 5-element array antennas
        CCI_9_9  // 9-channel receiver with 9-element array antennas
    };

    enum class StreamType {
        TcpClient,
        TcpServer,
        UdpClient,
        UdpServer,
        SerialPort
    };

    enum class AccessoryType {
        None = 0,
        GPS,
        Compass,
        Power,
        HybridGPSCompass
    };

    enum class ConnectionType {
        None = 0,
        LAN,
        SerialPort
    };
}

#endif
