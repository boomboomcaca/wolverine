#include "driver.h"
#include "acc/compass.h"
#include "acc/gps.h"
#include "acc/power.h"
#include "bll/cci_extension.h"
#include "bll/common_enum.h"
#include "bll/common_macro.h"
#include "bll/common_struct.h"
#include "bll/sse_extension.h"
#include "ccc/stream_factory.h"
#include "cfg/configurator.h"
#include "core/sdr_factory.h"
#include "misc/mutex_lock.h"
#include "misc/utils.h"
#include <cmath>
// #include <fstream>
#include <future>
#include <memory>
#include <regex>
#include <sstream>

using namespace bll;
using namespace cfg;
using namespace ccc;
using namespace misc;
using namespace acc;
namespace core {
    static double fir256_coefficients[FIXED_FIR_COUNT] = {
        0.1022731572242, -0.005861963548189, -0.007487435666755, -0.01009927423662,
        -0.01340771416092, -0.01711065903981, -0.02079048864125, -0.0241083553085,
        -0.02655374688565, -0.02794135927212, -0.02782752128463, -0.02576896681506,
        -0.02194878131208, -0.01609758607547, -0.008407546827345, 0.0009990424210404,
        0.01175443278487, 0.02350805280289, 0.03569620885575, 0.04789170534062,
        0.05940465978829, 0.06973404350184, 0.07838126536348, 0.08488437250909,
        0.08891492125663, 0.0902946630149, 0.08891492125663, 0.08488437250909,
        0.07838126536348, 0.06973404350184, 0.05940465978829, 0.04789170534062,
        0.03569620885575, 0.02350805280289, 0.01175443278487, 0.0009990424210404,
        -0.008407546827345, -0.01609758607547, -0.02194878131208, -0.02576896681506,
        -0.02782752128463, -0.02794135927212, -0.02655374688565, -0.0241083553085,
        -0.02079048864125, -0.01711065903981, -0.01340771416092, -0.01009927423662,
        -0.007487435666755, -0.005861963548189, 0.1022731572242};

    Driver::Driver(SDR &sdr, AntennaController &antenna_controller)
        : __dcp(),
          __dap(),
          __dss(),
          __dsd(),
          __drs(new DriverRealtimeState()),
          __dph(),
          __reset_timestamp(std::chrono::high_resolution_clock::now()),
          __radio_control_information(nullptr),
          __selected_antenna(nullptr),
          __keep_running_event(false, true),
          __keep_main_sampling_nonsuspendable_event(false, false),
          __keep_main_operation_nonsuspendable_event(false, false),
          __keep_ddc_nonsuspendable_event(false, false),
          __keep_audio_nonsuspendable_event(false, false),
          __main_sampling_semaphore(16),
          __main_operation_semaphore(0),
          __control_parameter_mutex(),
          __main_sampling_mutex(),
          __main_operation_mutex(),
          __ddc_processing_mutex(),
          __queue{MutexQueue<std::string>(500), MutexQueue<std::string>(500), MutexQueue<std::string>(500)},
          __level_calibration_buffer(nullptr),
          __spectrum_calibration_buffer(nullptr),
          __sdr(sdr),
          __antenna_controller(antenna_controller),
          __if_buffer_mutex(),
          __audio_buffer_mutex(),
          __measure_buffer_mutex(),
          __scan_buffer_mutex(),
          __if_data_stream(nullptr),
          __audio_data_stream(nullptr),
          __measure_data_stream(nullptr),
          __scan_data_stream(nullptr),
          __ddc_data_stream(nullptr),
          __device_data_stream(nullptr) {

        __sdr.get_radio_control_info(__radio_control_information);

        // std::memset(&__dcp, 0, sizeof(DriverControlParameters));
        __dcp.requested_media_type = __dcp.operation_media_type = MediaType::None;
        __dcp.frequency_mode = FrequencyMode::Fixed;
        int64_t frequency = 0;
        __sdr.get_frequency(frequency);
        __dcp.frequency = frequency;
        __dcp.start_frequency = 88000000;
        __dcp.stop_frequency = 108000000;
        __dcp.step_frequency = 25000;
        uint64_t span = 0;
        __sdr.get_bandwidth(span);
        __dcp.span = span;
        __dcp.bandwidth = span;
        __dcp.demodulation_bandwidth = span;
        __dcp.agc = true;
        __sdr.get_attenuation(__dcp.attenuation);
        __sdr.get_radio_frequency_mode(__dcp.radio_frequency_mode);
        __dcp.window = Window::Hanning;
        __dcp.arc = true;
        uint64_t sampling_rate = 0;
        __sdr.get_sampling_rate(sampling_rate);
        __dcp.rbw = static_cast<uint64_t>(sampling_rate * 1.0 / MAX_SAMPLING_COUNT);
        __dcp.auto_pscan_bandwidth = true;
        __dcp.pscan_bandwidth = 10000000;
        __dcp.auto_pscan_step = false;
        __dcp.fast_pscan = false;
        __dcp.demodulation = Demodulation::FM;
        __dcp.measure_squelch = true;
        __dcp.measure_threshold = -40;
        __dcp.measure_dwell_time = 0;
        __dcp.measure_time = 50;
        __dcp.measure_detection = Detection::Fast;
        __dcp.measure_bandwidth_xdb = 26;
        __dcp.measure_bandwidth_beta = 10;
        __dcp.measure_demodulation = Demodulation::FM;
        __dcp.measure_dfind_mode = DFindMode::Normal;
        __dcp.measure_dfind_average_time = 0;
        __dcp.measure_dfind_level_threshold = -40;
        __dcp.measure_dfind_quality_threshold = 20;
        __dcp.measure_dfind_bandwidth = __dcp.span;
        __dcp.measure_dfind_rbw = static_cast<uint64_t>(sampling_rate * 1.0 / MAX_DFIND_SAMPLING_COUNT);
        __dcp.measure_dfind_spectrum_output_index = 0;
        __dcp.measure_signal = true;
        __dcp.measure_signal_auto_threshold = true;
        __dcp.measure_signal_threshold = -40;
        __dcp.measure_signal_threshold_tolerance = 6;
        __dcp.measure_signal_concatenated_bandwidth = 100000;
        __dcp.measure_signal_minimum_bandwidth = 10000000;
        __dcp.measure_signal_maximum_bandwidth = 40000000;
        __dcp.mscan_count = 0;
        __dcp.ddc_count = 0;
        __dcp.mpscan_count = 0;
        __dcp.aac = true;
        __dcp.selected_antenna_id = "";
        __dcp.selected_antenna_polarization = Polarization::Vertical;
        __dcp.calibrating_level = false;
        __dcp.calibrating_spectrum = false;
        __dcp.calibrating_dfind_character = false;
        __dcp.current_calibrated_angle_of_dfind_character = 0;
        __dcp.calibrating_channels = false;
        __dcp.gps_enabled = false;
        __dcp.compass_enabled = false;
        __dcp.power_enabled = false;
        __dcp.sampling_step = __dcp.span;

        // std::memset(&__dap, 0, sizeof(DriverAggregatedParameters));
        __dap.level_counter = 0;
        __dap.level_sum = 0;
        __dap.scan_level_counter = 0;
        __dap.scan_level_sum = 0;
        __dap.scan_counter = 0;
        __dap.scan_buffer = std::make_unique<float[]>(MAX_SAMPLING_COUNT);
        std::memset(__dap.scan_buffer.get(), 0, MAX_SAMPLING_COUNT * sizeof(float));
        __dap.spectrum_counter = 0;
        __dap.spectrum_buffer = std::make_unique<float[]>(MAX_SAMPLING_COUNT * MAX_SAMPLING_CHANNEL_COUNT);
        std::memset(__dap.spectrum_buffer.get(), 0, MAX_SAMPLING_COUNT * MAX_SAMPLING_CHANNEL_COUNT * sizeof(float));

        __dap.dfind_counter = 0;
        __dap.temp_dfind_buffer = std::make_unique<std::complex<float>[]>(MAX_CCI_CHARACTER_COUNT_PER_ANGLE);
        std::memset(__dap.temp_dfind_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * sizeof(std::complex<float>));
        __dap.dfind_buffer = std::make_unique<std::complex<float>[]>(MAX_CCI_CHARACTER_COUNT_PER_ANGLE);
        std::memset(__dap.dfind_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * sizeof(std::complex<float>));

        __dap.dfpan_counter = std::make_unique<uint32_t[]>(MAX_DFIND_SAMPLING_COUNT);
        std::memset(__dap.dfpan_counter.get(), 0, MAX_DFIND_SAMPLING_COUNT * sizeof(uint32_t));
        __dap.temp_dfpan_buffer = std::make_unique<std::complex<float>[]>(MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT);
        std::memset(__dap.temp_dfpan_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT * sizeof(std::complex<float>));
        __dap.dfpan_buffer = std::make_unique<std::complex<float>[]>(MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT);
        std::memset(__dap.dfpan_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT * sizeof(std::complex<float>));

        for (auto index = 0; index < MAX_DDC_COUNT; ++index) {
            __dap.ddc_fm_raw_iq_point[index] = std::complex<int16_t>(0, 0);
        }
        __dap.fir256_buffer = std::make_unique<float[]>(FIXED_FIR_COUNT);
        std::memset(__dap.fir256_buffer.get(), 0, FIXED_FIR_COUNT * sizeof(float));
        for (auto index = 0; index < MAX_DDC_COUNT; ++index) {
            __dap.ddc_fir256_buffer[index] = std::make_unique<float[]>(FIXED_FIR_COUNT);
            std::memset(__dap.ddc_fir256_buffer[index].get(), 0, FIXED_FIR_COUNT * sizeof(float));
        }
        __dap.fir256_c_buffer = std::make_unique<std::complex<int16_t>[]>(FIXED_FIR_COUNT);
        std::memset(__dap.fir256_c_buffer.get(), 0, FIXED_FIR_COUNT * sizeof(std::complex<int16_t>));

        __dap.audio_sampling_rate = 0;
        __dap.audio_buffer = std::make_unique<int16_t[]>(MAX_AUDIO_SAMPLING_COUNT);
        std::memset(__dap.audio_buffer.get(), 0, MAX_AUDIO_SAMPLING_COUNT * sizeof(int16_t));
        __dap.valid_audio_data_count = 0;
        __dap.dfind_calibration_frequency = 0;
        __dap.dfind_calibration_buffer = std::make_unique<float[]>(MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_CCI_ANGLE_COUNT);
        std::memset(__dap.dfind_calibration_buffer.get(), 0, MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_CCI_ANGLE_COUNT * sizeof(float));
        __dap.dfind_correlation_buffer = std::make_unique<float[]>(MAX_CCI_ANGLE_COUNT);
        std::memset(__dap.dfind_correlation_buffer.get(), 0, MAX_CCI_ANGLE_COUNT * sizeof(float));

        // std::memset(&__dss, 0, sizeof(DriverSamplingState));
        __dss.counter = 0;
        __dss.scan_point_index = 0;
        auto frequency_minimum = __radio_control_information ? __radio_control_information->minimum_frequency : 20000000;
        auto frequency_maximum = __radio_control_information ? __radio_control_information->maximum_frequency : 8000000000;
        auto frequency_resolution = __radio_control_information ? __radio_control_information->frequency_resolution : 10000;
        auto frequency_count = (frequency_maximum - frequency_minimum) / frequency_resolution + 1;
        for (auto index = 0; index < MAX_MPSCAN_COUNT; ++index) {
            __dss.cached_scan_attenuation[index] = std::make_unique<int8_t[]>(frequency_count);
            std::memset(__dss.cached_scan_attenuation[index].get(), 0, frequency_count * sizeof(int8_t));
        }

        // std::memset(&__dsd, 0, sizeof(DriverStreamedData));
    }

    Driver::~Driver() {
        finalize();
    }

    bool Driver::initialize() {
        if (!initialize_data_process_handlers()) {
            return false;
        }
        if (!initialize_ddc()) {
            return false;
        }
        if (!initialize_aac_process()) {
            std::cerr << YELLOW << "Failed to initialize peripheral devices. GPS or compass feature will be disabled." << RESET << std::endl;
        }
        if (!initialize_calibration_data()) {
            std::cerr << YELLOW << "Failed to initialize calibration data. level or spectrum may be inaccurate." << RESET << std::endl;
        }

        return true;
    }

    bool Driver::finalize() {
        __keep_ddc_nonsuspendable_event.reset();
        __keep_audio_nonsuspendable_event.reset();
        __keep_main_operation_nonsuspendable_event.reset();
        __keep_main_sampling_nonsuspendable_event.reset();
        __keep_running_event.reset();

        for (auto index = 0; index < MAX_DDC_COUNT; ++index) {
            if (__ddc_processing_thread[index].joinable()) {
                __ddc_processing_thread[index].join();
            }
        }
        if (__main_operation_thread.joinable()) {
            __main_operation_thread.join();
        }
        if (__main_sampling_thread.joinable()) {
            __main_sampling_thread.join();
        }

        __dph.clear();

        return true;
    }

    bool Driver::initialize_data_process_handlers() {
        __dph.clear();

        __dph.push_back([&](DriverRealtimeState *drs) { process_iq(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_tdoa(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_level(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_spectrum(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_itu(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_audio(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_fscan(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_mscan(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_pscan(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_fast_pscan(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_dfind(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_dfpan(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_dfscan(drs); });
        __dph.push_back([&](DriverRealtimeState *drs) { process_sse(drs); });

        return true;
    }

    bool Driver::initialize_ddc() {
        for (auto index = 0; index < MAX_DDC_COUNT; ++index) {
            __ddc_sdr[index] = SDRFactory::create_sdr(0, index + 1);
            __dcp.ddc_control_parameter[index].demodulation = Demodulation::IQ;
            __dcp.ddc_control_parameter[index].bandwidth = 200000;
            if (!__ddc_sdr[index]) {
                return false;
            }
            if (!__ddc_sdr[index]->initialize()) {
                return false;
            }
        }

        return true;
    }

    bool Driver::initialize_aac_process() {
        const auto &accessories = Configurator::get_instance().get_accessories();
        for (auto &accessory : accessories) {
            StreamType stream_type;
            if (accessory.connection_type == ConnectionType::LAN) {
                stream_type = StreamType::TcpClient;
            } else if (accessory.connection_type == ConnectionType::SerialPort) {
                stream_type = StreamType::SerialPort;
            } else {
                continue;
            }

            std::vector<std::string> parameters;
            split(parameters, accessory.parameter, ":");
            if (parameters.size() != 2) {
                continue;
            }
            trim_whitespace(parameters[0]);
            trim_whitespace(parameters[1]);
            std::regex ip_range_regex("^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$");
            std::regex port_range_regex("^([1-9]\\d{0,3}|[1-5]\\d{4}|6[0-4]\\d{3}|65[0-4]\\d{2}|655[0-2]\\d|6553[0-5])$");
            std::regex baudrate_regex("^([1-9]\\d{0,7})$");
            if (!(std::regex_match(parameters[0], ip_range_regex) && std::regex_match(parameters[1], port_range_regex)) && !std::regex_match(parameters[1], baudrate_regex)) {
                continue;
            }

            auto stream = StreamFactory::create_stream(stream_type, parameters[0], std::stoul(parameters[1]));
            if (!stream || !stream->is_open()) {
                continue;
            }

            auto thread = std::thread([&, accessory_ = accessory, stream_ = std::move(stream)] {
                std::stringstream ss;
                uint8_t buffer[256] = {0};
                std::vector<uint8_t> discrete_buffer;
                discrete_buffer.reserve(256);
                uint32_t bytes_written = 0;
                uint32_t bytes_read = 0;
                std::string line;
                bool waiting_line_feed = false;

                switch (accessory_.type) {
                case AccessoryType::None:
                    break;
                case AccessoryType::Power:
                    while (this->__keep_running_event.wait(5)) {
                        if (!this->__device_data_stream) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(100));
                            continue;
                        }

                        uint8_t data[3] = {0x51, 0x31, 0xd};
                        if (!stream_->write(data, 3, bytes_written) || bytes_written != 3) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                            continue;
                        }

                        auto retry_count = 5;
                        while (retry_count-- > 0) {
                            if (!stream_->read(buffer, 256, bytes_read)) {
                                continue;
                            }
                            if (bytes_read > 0) {
                                auto buffer_end = buffer + bytes_read;
                                if (std::find(buffer, buffer_end, '\r') == buffer_end && std::find(buffer, buffer_end, '\n') == buffer_end) {
                                    discrete_buffer.insert(discrete_buffer.end(), buffer, buffer + bytes_read);
                                    if (discrete_buffer.size() < 256) {
                                        retry_count++;
                                        continue;
                                    }
                                }
                            }
                            break;
                        }

                        if (bytes_read == 0) {
                            continue;
                        }

                        std::string temp_string;
                        if (discrete_buffer.size() > 0) {
                            temp_string.assign((const char *)discrete_buffer.data(), discrete_buffer.size());
                            discrete_buffer.clear();
                        }
                        temp_string.append((const char *)buffer, bytes_read);
                        std::replace(temp_string.begin(), temp_string.end(), '\r', '\n');

                        ss << temp_string;
                        waiting_line_feed = (ss.str().back() != '\n');
                        while (std::getline(ss, line)) {
                            if (ss.tellg() == -1 && waiting_line_feed) {
                                break;
                            }
                            auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                            std::cout << std::put_time(std::localtime(&now), "%Y-%m-%d %H:%M:%S") << " - line(Power): " << line << std::endl;
                            if (line.size() == 0) {
                                continue;
                            }
                            this->__queue[2].push(line);
                        }
                        ss.str("");
                        ss.clear();
                        if (waiting_line_feed) {
                            ss << line;
                        }
                        std::this_thread::sleep_for(std::chrono::milliseconds(2000));
                    }
                    break;
                case AccessoryType::GPS:
                case AccessoryType::Compass:
                case AccessoryType::HybridGPSCompass:
                    while (this->__keep_running_event.wait(5)) {
                        if (!this->__device_data_stream) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(100));
                            continue;
                        }

                        bytes_read = 0;
                        if (!stream_->read(buffer, 256, bytes_read)) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(50));
                            continue;
                        }

                        ss << std::string((const char *)buffer, bytes_read);
                        waiting_line_feed = (ss.str().back() != '\n');
                        while (std::getline(ss, line)) {
                            if (ss.tellg() == -1 && waiting_line_feed) {
                                break;
                            }
                            if (line.size() == 0) {
                                continue;
                            }
                            // std::cout << "line(GPS): " << line << std::endl;
                            if (line.find("PTNTHPR") != std::string::npos) {
                                this->__queue[1].push(line);
                            } else {
                                this->__queue[0].push(line);
                            }
                        }
                        ss.str("");
                        ss.clear();
                        if (waiting_line_feed) {
                            ss << line;
                        }
                    }
                    break;
                }
            });
            if (!thread.joinable()) {
                return false;
            }
            thread.detach();
        }

        auto thread = std::thread([&] {
            GPSParser gps_parser(&__queue[0]);
            CompassParser compass_parser(&__queue[1]);
            PowerParser power_parser(&__queue[2]);

            auto device_buffer_front = std::make_unique<uint8_t[]>(MAX_STREAMED_DATA_SIZE);
            std::memset(device_buffer_front.get(), 0, MAX_STREAMED_DATA_SIZE);

            auto device_header = reinterpret_cast<RawDataHeader *>(device_buffer_front.get());
            device_header->version = sizeof(RawDataHeader);

            while (this->__keep_running_event.wait(5)) {
                if (!this->__device_data_stream) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    continue;
                }

                device_header->data_count = 0;

                auto device_buffer_rear = device_buffer_front.get() + sizeof(RawDataHeader);

                GPS gps;
                auto gps_enabled = false;
                {
                    MutexLock cpm_lock(this->__control_parameter_mutex);
                    gps_enabled = this->__dcp.gps_enabled;
                }

                if (gps_enabled && gps_parser.parse(gps, ACC_READ_TIMEOUT)) {
                    {
                        MutexLock cpm_lock(this->__control_parameter_mutex);
                        // MutexLock msm_lock(this->__main_sampling_mutex);
                        this->__drs->gps_timestamp_seconds = gps.timestamp_seconds;
                        this->__drs->gps_timestamp_nanoseconds = gps.timestamp_nanoseconds;
                    }

                    auto raw_data = reinterpret_cast<RawData *>(device_buffer_rear);
                    raw_data->tag = static_cast<uint32_t>(MediaType::GPS);
                    raw_data->version = sizeof(GPS);
                    raw_data->timestamp_seconds = gps.timestamp_seconds;
                    raw_data->timestamp_nanoseconds = gps.timestamp_nanoseconds;
                    raw_data->ddc_count = 0;
                    raw_data->ddc_index = 0;
                    raw_data->size = sizeof(RawData) + sizeof(GPS);

                    auto gps_data = reinterpret_cast<GPS *>(raw_data->data);
                    std::memcpy(gps_data, &gps, sizeof(GPS));

                    device_header->data_count++;
                    device_buffer_rear += raw_data->size;
                }

                Compass compass;
                auto compass_enabled = false;
                {
                    MutexLock cpm_lock(this->__control_parameter_mutex);
                    compass_enabled = this->__dcp.compass_enabled;
                }

                if (compass_enabled && compass_parser.parse(compass, ACC_READ_TIMEOUT)) {
                    // if (compass_parser.parse(compass, ACC_READ_TIMEOUT)) {
                    auto raw_data = reinterpret_cast<RawData *>(device_buffer_rear);
                    raw_data->tag = static_cast<uint32_t>(MediaType::Compass);
                    raw_data->version = sizeof(Compass);
                    raw_data->timestamp_seconds = gps.timestamp_seconds;
                    raw_data->timestamp_nanoseconds = gps.timestamp_nanoseconds;
                    raw_data->ddc_count = 0;
                    raw_data->ddc_index = 0;
                    raw_data->size = sizeof(RawData) + sizeof(Compass);

                    auto compass_data = reinterpret_cast<Compass *>(raw_data->data);
                    std::memcpy(compass_data, &compass, sizeof(Compass));

                    device_header->data_count++;
                    device_buffer_rear += raw_data->size;
                }

                Power power;
                auto power_enabled = false;
                {
                    MutexLock cpm_lock(this->__control_parameter_mutex);
                    power_enabled = this->__dcp.power_enabled;
                }
                if (power_enabled && power_parser.parse(power, ACC_READ_TIMEOUT)) {
                    auto raw_data = reinterpret_cast<RawData *>(device_buffer_rear);
                    raw_data->tag = static_cast<uint32_t>(MediaType::Power);
                    raw_data->version = sizeof(Power);
                    raw_data->timestamp_seconds = gps.timestamp_seconds;
                    raw_data->timestamp_nanoseconds = gps.timestamp_nanoseconds;
                    raw_data->ddc_count = 0;
                    raw_data->ddc_index = 0;
                    raw_data->size = sizeof(RawData) + sizeof(Power);

                    auto power_data = reinterpret_cast<Power *>(raw_data->data);
                    std::memcpy(power_data, &power, sizeof(Power));

                    device_header->data_count++;
                    device_buffer_rear += raw_data->size;
                }

                auto size = device_buffer_rear - device_buffer_front.get();
                uint32_t byte_sent = 0;
                if (size > sizeof(RawDataHeader)) {
                    this->__device_data_stream->write(device_buffer_front.get(), static_cast<uint32_t>(size), byte_sent);
                }
            }
        });
        if (!thread.joinable()) {
            return false;
        }
        thread.detach();

        return true;
    }

    bool Driver::initialize_calibration_data() {
        return false;
    }

    bool Driver::reset_buffers() {
        __dap.level_counter = 0;
        __dap.level_sum = 0;

        __dap.scan_level_counter = 0;
        __dap.scan_level_sum = 0;

        if (__dap.scan_counter > 0) {
            __dap.scan_counter = 0;
            std::memset(__dap.scan_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT);
        }

        if (__dap.spectrum_counter > 0) {
            __dap.spectrum_counter = 0;
            std::memset(__dap.spectrum_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT * MAX_SAMPLING_CHANNEL_COUNT);
        }

        if (__dap.dfind_counter > 0) {
            __dap.dfind_counter = 0;
            std::memset(__dap.temp_dfind_buffer.get(), 0, sizeof(std::complex<float>) * MAX_CCI_CHARACTER_COUNT_PER_ANGLE);
            std::memset(__dap.dfind_buffer.get(), 0, sizeof(std::complex<float>) * MAX_CCI_CHARACTER_COUNT_PER_ANGLE);
        }

        std::memset(__dap.dfpan_counter.get(), 0, sizeof(uint32_t) * MAX_DFIND_SAMPLING_COUNT);
        std::memset(__dap.temp_dfpan_buffer.get(), 0, sizeof(std::complex<float>) * MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT);
        std::memset(__dap.dfpan_buffer.get(), 0, sizeof(std::complex<float>) * MAX_CCI_CHARACTER_COUNT_PER_ANGLE * MAX_DFIND_SAMPLING_COUNT);

        if (__dap.valid_audio_data_count > 0) {
            __dap.valid_audio_data_count = 0;
            std::memset(__dap.audio_buffer.get(), 0, sizeof(int16_t) * MAX_AUDIO_SAMPLING_COUNT);
        }

        __dap.dfind_calibration_frequency = 0;

        return true;
    }

    bool Driver::get_sampling_frequency_and_bandwidth(uint64_t &frequency, uint64_t &bandwidth) {
        switch (__dcp.frequency_mode) {
        case FrequencyMode::Fixed:
            __dcp.operation_media_type = (__dcp.requested_media_type & (MediaType::IQ | MediaType::Level | MediaType::Spectrum |
                                                                        MediaType::Audio | MediaType::ITU | MediaType::TDOA |
                                                                        MediaType::DFind | MediaType::DFPan | MediaType::SSE));
            frequency = __dcp.frequency;
            bandwidth = __dcp.span;
            break;
        case FrequencyMode::DDC:
            __dcp.operation_media_type = (__dcp.requested_media_type &
                                          (MediaType::Level |
                                           MediaType::Spectrum));
            frequency = __dcp.frequency;
            bandwidth = __dcp.span;
            break;
        case FrequencyMode::FScan:
            __dcp.operation_media_type = (__dcp.requested_media_type & MediaType::Scan);
            if (__dcp.operation_media_type != MediaType::None) {
                __dcp.operation_media_type = (__dcp.requested_media_type & (MediaType::IQ | MediaType::Level | MediaType::Spectrum |
                                                                            MediaType::Audio | MediaType::ITU | MediaType::Scan));
            }
            __dcp.sampling_step = __dcp.step_frequency < 1000 ? 1000 : (__dcp.step_frequency > 1000000 ? 1000000 : __dcp.step_frequency);
            frequency = __dcp.start_frequency;
            bandwidth = __dcp.span;
            break;
        case FrequencyMode::PScan:
        case FrequencyMode::MPScan:
        case FrequencyMode::DFScan:
            if (__dcp.start_frequency < __dcp.stop_frequency) {
                __dcp.operation_media_type = (__dcp.requested_media_type & (MediaType::Scan | MediaType::DFScan));
                __dcp.sampling_step = __dcp.auto_pscan_bandwidth ? __radio_control_information->bandwidth_control_info[0].bandwidth : __dcp.pscan_bandwidth;
                // __dcp.sampling_step = __radio_control_information->bandwidth_control_info[2].bandwidth;
                frequency = __dcp.start_frequency + __dcp.sampling_step / 2;
                if (frequency > __dcp.stop_frequency) {
                    frequency = __dcp.stop_frequency;
                }
                bandwidth = __dcp.sampling_step;
            } else {
                return false;
            }
            break;
        case FrequencyMode::MScan:
            if (__dcp.mscan_count > 0) {
                __dcp.operation_media_type = (__dcp.requested_media_type & MediaType::Scan);
                if (__dcp.operation_media_type != MediaType::None) {
                    __dcp.operation_media_type = (__dcp.requested_media_type & (MediaType::IQ | MediaType::Level | MediaType::Spectrum |
                                                                                MediaType::Audio | MediaType::ITU | MediaType::Scan));
                }
                frequency = __dcp.mscan_control_parameter[0].frequency;
                bandwidth = __dcp.mscan_control_parameter[0].bandwidth;
                __dcp.demodulation_bandwidth = bandwidth;
            } else {
                return false;
            }
            break;
        }

        return true;
    }

    bool Driver::get_sampling_points_per_channel(uint32_t &sampling_points_per_channel) {
        uint64_t sampling_rate = 0;
        if (!__sdr.get_sampling_rate(sampling_rate)) {
            return false;
        }

        switch (__dcp.frequency_mode) {
        case FrequencyMode::Fixed:
        case FrequencyMode::DDC:
            if ((__dcp.operation_media_type & (MediaType::DFind | MediaType::DFPan | MediaType::SSE)) != MediaType::None) {
                for (auto points = MIN_DFIND_SAMPLING_COUNT; points <= MAX_DFIND_SAMPLING_COUNT; points <<= 1) {
                    if (sampling_rate / points <= __dcp.measure_dfind_rbw) {
                        sampling_points_per_channel = points;
                        return true;
                    }
                }
            } else {
                if (__dcp.arc) {
                    /**
                     * @brief Priorities: TDOA > ITU > AUDIO > Spectrum
                     */

                    if ((__dcp.operation_media_type & MediaType::TDOA) != MediaType::None) {
                        sampling_points_per_channel = FIXED_SAMPING_COUNT_FOR_TDOA;
                    } else if ((__dcp.operation_media_type & MediaType::ITU) != MediaType::None) {
                        sampling_points_per_channel = FIXED_SAMPING_COUNT_FOR_ITU;
                        // } else if ((__dcp.operation_media_type & MediaType::Audio) != MediaType::None) {
                        //     sampling_points_per_channel = FIXED_SAMPING_COUNT_FOR_AUDIO;
                    } else if ((__dcp.operation_media_type & MediaType::Spectrum) != MediaType::None) {
                        sampling_points_per_channel = FIXED_SAMPLING_COUNT_FOR_SPECTRUM;
                    } else {
                        sampling_points_per_channel = MIN_SAMPLING_COUNT;
                    }
                    return true;
                } else {
                    for (auto points = MIN_SAMPLING_COUNT; points <= MAX_SAMPLING_COUNT; points <<= 1) {
                        if (sampling_rate / points <= __dcp.rbw) {
                            sampling_points_per_channel = points;
                            return true;
                        }
                    }
                }
            }
            break;
        case FrequencyMode::PScan:
        case FrequencyMode::MPScan:
        case FrequencyMode::DFScan:
            if (__dcp.auto_pscan_step) {
                sampling_points_per_channel = AUTO_PSCAN_SAMPLING_COUNT;
                __dcp.step_frequency = sampling_rate / sampling_points_per_channel;
            } else {
                for (auto points = MIN_SAMPLING_COUNT; points <= MAX_SAMPLING_COUNT; points <<= 1) {
                    if (sampling_rate / points <= __dcp.step_frequency) {
                        sampling_points_per_channel = points;
                        return true;
                    }
                }
            }
            break;
        default:
            if ((__dcp.operation_media_type & (MediaType::IQ | MediaType::Level | MediaType::Spectrum |
                                               MediaType::Audio | MediaType::ITU)) != MediaType::None) {
                if (__dcp.arc) {
                    /**
                     * @brief Priorities:   TDOA > ITU > AUDIO > Spectrum
                     */

                    if ((__dcp.operation_media_type & MediaType::TDOA) != MediaType::None) {
                        sampling_points_per_channel = FIXED_SAMPING_COUNT_FOR_TDOA;
                    } else if ((__dcp.operation_media_type & MediaType::ITU) != MediaType::None) {
                        sampling_points_per_channel = FIXED_SAMPING_COUNT_FOR_ITU;
                        // } else if ((__dcp.operation_media_type & MediaType::Audio) != MediaType::None) {
                        //     sampling_points_per_channel = FIXED_SAMPING_COUNT_FOR_AUDIO;
                    } else if ((__dcp.operation_media_type & MediaType::Spectrum) != MediaType::None) {
                        sampling_points_per_channel = FIXED_SAMPLING_COUNT_FOR_SPECTRUM;
                    } else {
                        sampling_points_per_channel = MIN_SAMPLING_COUNT;
                    }
                    return true;
                } else {
                    for (auto points = MIN_SAMPLING_COUNT; points <= MAX_SAMPLING_COUNT; points <<= 1) {
                        if (sampling_rate / points <= __dcp.rbw) {
                            sampling_points_per_channel = points;
                            return true;
                        }
                    }
                }
            } else {
                sampling_points_per_channel = MIN_SAMPLING_COUNT;
            }
            break;
        }

        return false;
    }

    bool Driver::transit_antenna_switch(uint64_t frequency, AntennaType antenna_type) {
        Antenna *antenna = nullptr;
        bool succeeded_in_selecting_antenna = false;
        if (antenna_type == AntennaType::None) {
            antenna_type = AntennaType::Monitoring;
        }

        if (__dcp.aac) {
            succeeded_in_selecting_antenna = __antenna_controller.select_antenna(antenna_type, __dcp.selected_antenna_polarization, frequency, antenna);
            if (!succeeded_in_selecting_antenna && antenna_type == AntennaType::Monitoring) {
                succeeded_in_selecting_antenna = __antenna_controller.select_antenna(AntennaType::DirectionFinding, __dcp.selected_antenna_polarization, frequency, antenna);
            }
        } else {
            succeeded_in_selecting_antenna = __antenna_controller.select_antenna(__dcp.selected_antenna_id, antenna);
        }

        if (succeeded_in_selecting_antenna && antenna && antenna != __selected_antenna) {
            if (__selected_antenna) {
                auto cci = dynamic_cast<CCIExtension *>(__selected_antenna);
                if (__dcp.calibrating_dfind_character && cci) {
                    cci->flush_character();
                }
                __selected_antenna->switch_off(__sdr);
            }
            __selected_antenna = antenna;
            return __selected_antenna->switch_on(__sdr);
        }

        return succeeded_in_selecting_antenna;
    }

    bool Driver::update_sampling_state() {

        uint64_t frequency = 0;
        uint64_t bandwidth = 0;
        if (!get_sampling_frequency_and_bandwidth(frequency, bandwidth)) {
            __dcp.operation_media_type = MediaType::None;
            return false;
        }

        __dss.counter++;
        __dss.scan_segment_index = 0;
        __dss.scan_point_index = 0;

        __dss.ongoing_tdoa = (__dcp.frequency_mode == FrequencyMode::Fixed) && ((__dcp.operation_media_type & MediaType::TDOA) != MediaType::None);
        __dss.ongoing_direction_finding = ((__dcp.frequency_mode == FrequencyMode::Fixed) && (__dcp.operation_media_type & (MediaType::DFind | MediaType::DFPan | MediaType::SSE)) != MediaType::None) ||
                                          ((__dcp.frequency_mode == FrequencyMode::DFScan) && (__dcp.operation_media_type & (MediaType::DFind | MediaType::DFPan | MediaType::DFScan | MediaType::SSE)) != MediaType::None);
        __dss.ongoing_fast_pscan = __dcp.fast_pscan && (__dcp.frequency_mode == FrequencyMode::PScan) && ((__dcp.operation_media_type & MediaType::Scan) != MediaType::None);

        auto trigger_type = __dss.ongoing_tdoa ? SamplingTriggerMode::TDOA
                                               : (__dss.ongoing_direction_finding ? SamplingTriggerMode::DirectionFinding
                                                                                  : (__dss.ongoing_fast_pscan ? SamplingTriggerMode::MonitoringScan
                                                                                                              : SamplingTriggerMode::Monitoring));

        if (__dcp.frequency_mode != FrequencyMode::Fixed && __dcp.frequency_mode != FrequencyMode::DDC) {
            auto frequency_count = (__radio_control_information->maximum_frequency - __radio_control_information->minimum_frequency) / __radio_control_information->frequency_resolution + 1;
            for (auto index = 0; index < MAX_MPSCAN_COUNT; ++index) {
                std::memset(__dss.cached_scan_attenuation[index].get(), 0, frequency_count);
            }
        }

        __sdr.reset_data_capture();

        __sdr.set_attenuation(__dcp.attenuation);
        __sdr.get_attenuation(__dcp.attenuation);
        __sdr.set_sampling_trigger_mode(trigger_type);

        if (__dss.ongoing_fast_pscan) {
            if (__dcp.start_frequency >= __dcp.stop_frequency || __dcp.sampling_step <= 0) {
                return false;
            }
            __dss.fast_pscan_frequency_count = (__dcp.stop_frequency - __dcp.start_frequency) / __dcp.sampling_step + (((__dcp.stop_frequency - __dcp.start_frequency) % __dcp.sampling_step) ? 1 : 0);
            // __dss.fast_pscan_frequency_count = (__dcp.stop_frequency - __dcp.start_frequency) / __dcp.sampling_step + 1;
            std::unique_ptr<int64_t[]> frequencies(new int64_t[__dss.fast_pscan_frequency_count]);
            // std::unique_ptr<int32_t[]> antenna_codes(new int32_t[__dss.fast_pscan_frequency_count]);
            for (auto index = 0; index < __dss.fast_pscan_frequency_count; ++index) {
                frequencies[index] = __dcp.start_frequency + __dcp.sampling_step / 2 + index * __dcp.sampling_step;
                if (frequencies[index] > __dcp.stop_frequency) {
                    frequencies[index] = __dcp.stop_frequency;
                }
                // antenna_codes[index] = 0;
            }
            __sdr.set_frequencies(frequencies.get(), bandwidth, nullptr, __dss.fast_pscan_frequency_count); // TODO: add real antenna codes.
        } else {
            __sdr.set_bandwidth(bandwidth);
            __sdr.set_frequency(frequency);
            transit_antenna_switch(frequency, __dss.ongoing_direction_finding ? AntennaType::DirectionFinding : AntennaType::Monitoring);
            auto antenna_type = AntennaType::None;
            if (__selected_antenna) {
                __selected_antenna->get_antenna_type(antenna_type);
                if (__dss.ongoing_direction_finding && antenna_type != AntennaType::DirectionFinding) {
                    __dss.ongoing_direction_finding = false;
                }
            }
        }

        get_sampling_points_per_channel(__dss.points_per_channel);
        __dss.invalid_points_per_channel = 0;
        __dss.total_points = __dss.points_per_channel;
        if (__dss.ongoing_fast_pscan) {
            __dss.total_points *= __dss.fast_pscan_frequency_count;
        } else if (__dss.ongoing_direction_finding) {
            float invalid_data_ratio = 0;
            __sdr.get_invalid_data_ratio(invalid_data_ratio);
            __dss.invalid_points_per_channel = static_cast<uint32_t>(invalid_data_ratio * __dss.points_per_channel);
            auto cci = dynamic_cast<CCIExtension *>(__selected_antenna);
            uint32_t group_count = 1;
            if (cci && cci->get_dfind_group_count(group_count)) {
                __dss.total_points *= get_channel_count() * group_count;
            }
        }

        reset_buffers();
        transit_all_thread_states();

        return true;
    }

    void Driver::preset_next_frequency(DriverRealtimeState *drs) {
        if ((__dcp.frequency_mode == FrequencyMode::FScan || __dcp.frequency_mode == FrequencyMode::MScan) &&
            __dcp.measure_squelch &&
            drs->average_level > __dcp.measure_threshold &&
            __dss.next_dwelling_timestamp <= __reset_timestamp) {
            __dss.next_dwelling_timestamp = drs->timestamp + std::chrono::milliseconds(__dcp.measure_dwell_time);
        }

        // Measure time or dwell time take no effect on DFScan mode or fixed mode with DFPan
        if (__dcp.frequency_mode == FrequencyMode::DFScan || (__dcp.frequency_mode == FrequencyMode::Fixed && (__dcp.operation_media_type & MediaType::DFPan) != MediaType::None)) {
            drs->ongoing_pan_dfinding_measuring = drs->timestamp < __dss.next_dfind_timestamp;
            if (drs->ongoing_pan_dfinding_measuring) {
                return;
            }
            __dss.next_dfind_timestamp = drs->timestamp + std::chrono::milliseconds(__dcp.measure_dfind_average_time);
        } else {
            drs->ongoing_measuring = drs->timestamp < __dss.next_measure_timestamp;
            if (drs->ongoing_measuring) {
                return;
            }
            __dss.next_measure_timestamp = (__dcp.measure_detection == Detection::Fast) ? __reset_timestamp : (drs->timestamp + std::chrono::milliseconds(__dcp.measure_time));

            drs->ongoing_dwelling = drs->timestamp < __dss.next_dwelling_timestamp;
            if (drs->ongoing_dwelling) {
                return;
            }
            __dss.next_dwelling_timestamp = __reset_timestamp;
        }

        // fixed or ddc will not require frequency change
        if (__dcp.frequency_mode == FrequencyMode::Fixed || __dcp.frequency_mode == FrequencyMode::DDC) {
            return;
        }

        if (__dcp.agc) {
            __dss.cached_scan_attenuation[__dss.scan_segment_index][drs->scan_point_index] = drs->attenuation;
        }

        if (drs->is_amplitude_overflow) {
            return;
        }

        __sdr.reset_data_capture();

        auto frequency = drs->frequency;
        __dss.scan_point_index++;
        switch (__dcp.frequency_mode) {
        case FrequencyMode::FScan:
            frequency += __dcp.sampling_step;
            if (frequency > static_cast<int64_t>(__dcp.stop_frequency)) {
                __dss.scan_point_index = 0;
                __dss.scan_segment_index = 0;
                frequency = __dcp.start_frequency;
            }
            break;
        case FrequencyMode::PScan:
        case FrequencyMode::DFScan:
            frequency += __dcp.sampling_step;
            if (frequency >= static_cast<int64_t>(__dcp.stop_frequency)) {
                if (frequency - __dcp.sampling_step / 2 < __dcp.stop_frequency) {
                    frequency = __dcp.stop_frequency;
                } else {
                    __dss.scan_point_index = 0;
                    __dss.scan_segment_index = 0;
                    frequency = __dcp.start_frequency + __dcp.sampling_step / 2;
                    if (frequency > static_cast<int64_t>(__dcp.stop_frequency)) {
                        frequency = __dcp.stop_frequency;
                    }
                }
            }
            break;
        case FrequencyMode::MPScan:
            frequency += __dcp.sampling_step;
            if (frequency >= static_cast<int64_t>(__dcp.stop_frequency)) {
                if (frequency - __dcp.sampling_step / 2 < __dcp.stop_frequency) {
                    frequency = __dcp.stop_frequency;
                } else {
                    __dss.scan_point_index = 0;
                    __dss.scan_segment_index = (__dss.scan_segment_index + 1) % __dcp.mpscan_count;
                    __dcp.start_frequency = __dcp.mpscan_control_parameter[__dss.scan_segment_index].start_frequency;
                    __dcp.stop_frequency = __dcp.mpscan_control_parameter[__dss.scan_segment_index].stop_frequency;
                    __dcp.step_frequency = __dcp.mpscan_control_parameter[__dss.scan_segment_index].step_frequency;
                    get_sampling_points_per_channel(__dss.points_per_channel);

                    frequency = __dcp.start_frequency + __dcp.sampling_step / 2;
                    if (frequency > static_cast<int64_t>(__dcp.stop_frequency)) {
                        frequency = static_cast<int64_t>(__dcp.stop_frequency);
                    }
                }
            }
        case FrequencyMode::MScan:
            if (__dss.scan_point_index >= __dcp.mscan_count) {
                __dss.scan_point_index = 0;
            }
            frequency = __dcp.mscan_control_parameter[__dss.scan_point_index].frequency;
            auto bandwidth = __dcp.mscan_control_parameter[__dss.scan_point_index].bandwidth;
            __dcp.demodulation_bandwidth = bandwidth;
            __sdr.set_bandwidth(bandwidth);
            break;
        }

        if (!drs->ongoing_fast_pscan) {
            __sdr.set_frequency(frequency);
            if (__dcp.agc) {
                auto attenuation = __dss.cached_scan_attenuation[__dss.scan_segment_index][__dss.scan_point_index];
                __sdr.set_attenuation(attenuation);
            }

            if (!__selected_antenna || !__selected_antenna->frequency_in_range(frequency)) {
                transit_antenna_switch(frequency, drs->ongoing_direction_finding ? AntennaType::DirectionFinding : AntennaType::Monitoring);
            }
        }
    }

    void Driver::transit_all_thread_states() {
        transit_ddc_thread_state();
        transit_audio_thread_state();
        transit_main_thread_state();
    }

    void Driver::transit_main_thread_state() {
        __dss.next_scan_timestamp = __reset_timestamp;
        __dss.next_dwelling_timestamp = __reset_timestamp;

        auto timestamp = std::chrono::high_resolution_clock::now();
        __dss.next_measure_timestamp = (__dcp.measure_detection == Detection::Fast) ? __reset_timestamp : (timestamp + std::chrono::milliseconds(__dcp.measure_time));
        __dss.next_dfind_timestamp = timestamp + std::chrono::milliseconds(__dcp.measure_dfind_average_time);

        if (!__main_sampling_thread.joinable()) {
            __main_sampling_thread = std::thread(&Driver::main_sampling_callback, this);
        }
        if (!__main_operation_thread.joinable()) {
            __main_operation_thread = std::thread(&Driver::main_operation_callback, this);
        }
        if (__dcp.operation_media_type != MediaType::None) {
            __keep_main_sampling_nonsuspendable_event.set();
            __keep_main_operation_nonsuspendable_event.set();
        } else {
            __keep_main_sampling_nonsuspendable_event.reset();
            __keep_main_operation_nonsuspendable_event.reset();
        }
    }

    void Driver::transit_ddc_thread_state() {
        auto any_ddc_enabled = false;
        if (__dcp.frequency_mode == FrequencyMode::DDC &&
            __dcp.span > __radio_control_information->narrow_bandwidth &&
            (__dcp.operation_media_type & MediaType::Spectrum) != MediaType::None) {
            for (auto index = 0; index < MAX_DDC_COUNT; ++index) {
                auto &ddc = __dcp.ddc_control_parameter[index];
                any_ddc_enabled = ddc.enabled && ddc.bandwidth <= __radio_control_information->narrow_bandwidth && std::fabs(ddc.frequency - __dcp.frequency) <= ddc.bandwidth / 2;
                if (any_ddc_enabled) {
                    break;
                }
            }
            if (any_ddc_enabled && __dcp.ddc_center_frequency != __dcp.frequency) {
                for (auto index = 0; index < MAX_DDC_COUNT; ++index) {
                    __ddc_sdr[index]->reset_data_capture();
                    auto &ddc = __dcp.ddc_control_parameter[index];
                    auto frequency_delta = ddc.frequency - __dcp.ddc_center_frequency;
                    if (ddc.enabled && ddc.bandwidth <= MAX_DEMODULATION_BANDWIDTH && std::fabs(frequency_delta) <= ddc.bandwidth / 2) {
                        uint64_t bandwidth = 0;
                        __ddc_sdr[index]->get_bandwidth(bandwidth);
                        int64_t frequency = 0;
                        __ddc_sdr[index]->get_frequency(frequency);
                        if (bandwidth != ddc.bandwidth || frequency != frequency_delta) {
                            __ddc_sdr[index]->stop();
                            __ddc_sdr[index]->set_bandwidth(ddc.bandwidth);
                            __ddc_sdr[index]->set_frequency(ddc.frequency - __dcp.frequency);
                        }
                    }
                }
                __dcp.ddc_center_frequency = __dcp.frequency;
            }
        }

        if (MAX_DDC_THREAD_COUNT > 0) {
            auto ddc_channel_count_per_thread = MAX_DDC_COUNT / MAX_DDC_THREAD_COUNT;
            for (auto index = 0; index < MAX_DDC_THREAD_COUNT; ++index) {
                auto start_ddc_index = index * ddc_channel_count_per_thread;
                auto end_ddc_index = start_ddc_index + ddc_channel_count_per_thread;
                if (index == MAX_DDC_THREAD_COUNT - 1) {
                    end_ddc_index = MAX_DDC_COUNT;
                }
                auto need_to_start_thread = false;
                for (auto index = start_ddc_index; index < end_ddc_index; ++index) {
                    auto &ddc = __dcp.ddc_control_parameter[index];
                    need_to_start_thread = ddc.enabled && ddc.bandwidth <= __radio_control_information->narrow_bandwidth && std::fabs(ddc.frequency - __dcp.frequency) <= ddc.bandwidth / 2;
                    if (need_to_start_thread) {
                        break;
                    }
                }
                if (!need_to_start_thread) {
                    continue;
                }
                if (!__ddc_processing_thread[index].joinable()) {
                    __ddc_processing_thread[index] = std::thread(&Driver::ddc_processing_callback, this, start_ddc_index, end_ddc_index);
                }
            }
        }

        if (any_ddc_enabled) {
            __keep_ddc_nonsuspendable_event.set();
        } else {
            __keep_ddc_nonsuspendable_event.reset();
        }
    }

    void Driver::transit_audio_thread_state() {
        if (MAX_DDC_COUNT > 0 &&
            ((__dcp.operation_media_type & MediaType::Audio) != MediaType::None) &&
            (__dcp.frequency_mode == FrequencyMode::Fixed || __dcp.frequency_mode == FrequencyMode::MScan || __dcp.frequency_mode == FrequencyMode::FScan)) {
            if (!__audio_demodulating_thread.joinable()) {
                __audio_demodulating_thread = std::thread(&Driver::audio_demodulating_callback, this, 0);
            }
        } else {
            __keep_audio_nonsuspendable_event.reset();
        }
    }

    void Driver::main_sampling_callback() {

        DriverRealtimeState *drs = __drs.get();

        auto agc_timestamp = std::chrono::high_resolution_clock::now();
        while (__keep_running_event.wait(5)) {
            if (!__keep_main_sampling_nonsuspendable_event.wait(20)) {
                continue;
            }
            if (!__main_sampling_semaphore.wait(20)) {
                continue;
            }

            MutexLock msm_lock(__main_sampling_mutex);

            drs->counter = __dss.counter;
            drs->total_points = __dss.total_points;
            drs->points_per_channel = __dss.points_per_channel;
            drs->invalid_points_per_channel = __dss.invalid_points_per_channel;
            drs->scan_segment_index = __dss.scan_segment_index;
            drs->scan_point_index = __dss.scan_point_index;
            drs->ongoing_direction_finding = __dss.ongoing_direction_finding;
            drs->ongoing_tdoa = __dss.ongoing_tdoa;
            drs->ongoing_fast_pscan = __dss.ongoing_fast_pscan;

            __sdr.reset_data_capture();

            __sdr.get_frequency(drs->frequency);
            __sdr.get_bandwidth(drs->bandwidth);
            __sdr.get_attenuation(drs->attenuation);
            __sdr.get_sampling_rate(drs->sampling_rate);
            __sdr.set_data_count(drs->points_per_channel);

            // Direction finding requires data sampling type to be FFT
            drs->sampling_data_type = drs->ongoing_direction_finding
                                          ? SamplingDataTypeEx::DF_FFT
                                          : ((drs->ongoing_fast_pscan || __dcp.frequency_mode == FrequencyMode::PScan || __dcp.frequency_mode == FrequencyMode::MPScan) ? SamplingDataTypeEx::RM_FFT : SamplingDataTypeEx::IQ);
            // drs->sampling_data_type = drs->ongoing_direction_finding ? SamplingDataTypeEx::DF_FFT :(drs->ongoing_fast_pscan ? SamplingDataTypeEx::RM_FFT : SamplingDataTypeEx::IQ);
            // drs->sampling_data_type = drs->ongoing_fast_pscan ? SamplingDataTypeEx::RM_FFT : SamplingDataTypeEx::IQ;

            if (drs->sampling_data_type == SamplingDataTypeEx::IQ) {
                drs->buffer = std::make_unique<uint8_t[]>(drs->total_points * sizeof(std::complex<int16_t>));
            } else if (drs->sampling_data_type == SamplingDataTypeEx::RM_FFT) {
#ifdef Z702DX
                drs->buffer = std::make_unique<uint8_t[]>(drs->total_points * sizeof(int32_t));
#else
                drs->buffer = std::make_unique<uint8_t[]>(drs->total_points * sizeof(float));
#endif
            } else if (drs->sampling_data_type == SamplingDataTypeEx::DF_FFT) {
                drs->buffer = std::make_unique<uint8_t[]>(drs->total_points * sizeof(std::complex<float>));
            }

            if (drs->ongoing_fast_pscan) {
                switch (__dcp.measure_detection) {
                case Detection::Peak:
                    __sdr.set_detection_of_fft_mode(InnerDetection::Peak, __dcp.measure_time);
                    break;
                case Detection::Average:
                case Detection::RMS:
                    __sdr.set_detection_of_fft_mode(InnerDetection::Average, __dcp.measure_time);
                    break;
                case Detection::Valley:
                    __sdr.set_detection_of_fft_mode(InnerDetection::Valley, __dcp.measure_time);
                    break;
                default:
                    __sdr.set_detection_of_fft_mode(InnerDetection::Fast);
                    break;
                }
            }

            // update the timestamp before capture data to avoid the timestamp of the previous frequency
            uint32_t buffer_size;
            drs->timestamp = std::chrono::high_resolution_clock::now();
            drs->is_ddc_valid = false;
            if (!__sdr.capture_data(drs->buffer.get(), drs->total_points, buffer_size, drs->sampling_data_type == SamplingDataTypeEx::IQ ? SamplingDataType::IQ : SamplingDataType::FFT)) {
                __main_sampling_semaphore.release();
                continue;
            }

            drs->minimum_level = drs->maximum_level = drs->average_level = 0;
            if (drs->sampling_data_type == SamplingDataTypeEx::IQ) {
                // drs->minimum_level = get_minimum_level(reinterpret_cast<int16_t *>(drs->buffer.get()), drs->points_per_channel * 2);
                // drs->maximum_level = get_maximum_level(reinterpret_cast<int16_t *>(drs->buffer.get()), drs->points_per_channel * 2);
                drs->average_level = get_average_level(reinterpret_cast<int16_t *>(drs->buffer.get()), drs->points_per_channel * 2);

                if (drs->ongoing_tdoa) {
                    auto time = std::chrono::system_clock::now();
                    auto duration = time.time_since_epoch();
                    auto nanoseconds = std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count();
                    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration).count();

                    drs->system_timestamp_seconds = static_cast<uint32_t>(seconds);
                    drs->system_timestamp_nanoseconds = static_cast<uint32_t>(nanoseconds - seconds * 1000000000);
                }

                drs->is_amplitude_overflow = false;
                if (drs->average_level > OVERFLOWED_AMPLITUDE && drs->attenuation < __radio_control_information->maximum_attenuation) {
                    auto attenuation = drs->attenuation + 10 > __radio_control_information->maximum_attenuation ? __radio_control_information->maximum_attenuation : drs->attenuation + 10;
                    if (__sdr.set_attenuation(attenuation)) {
                        // __sdr.reset_data_capture();
                    }
                    drs->is_amplitude_overflow = true;
                } else if (__dcp.agc && ((drs->average_level > AGC_BOUNDARY_AMPLITUDE && drs->attenuation < __radio_control_information->maximum_attenuation) ||
                                         (drs->average_level < AGC_BOUNDARY_AMPLITUDE && drs->attenuation > 0 && drs->timestamp > agc_timestamp))) {
                    agc_timestamp = drs->timestamp + std::chrono::milliseconds(100);
                    if (__sdr.set_attenuation(static_cast<int32_t>(drs->attenuation + drs->average_level - AGC_BOUNDARY_AMPLITUDE))) {
                        // __sdr.reset_data_capture();
                    }
                }
                __sdr.get_attenuation(drs->attenuation);
                drs->average_level += drs->attenuation;
            }

            if (MAX_DDC_COUNT > 0 &&
                ((__dcp.operation_media_type & MediaType::Audio) != MediaType::None) &&
                (__dcp.frequency_mode == FrequencyMode::Fixed || __dcp.frequency_mode == FrequencyMode::MScan || __dcp.frequency_mode == FrequencyMode::FScan) &&
                __dcp.measure_squelch &&
                drs->average_level > __dcp.measure_threshold) {
                __keep_audio_nonsuspendable_event.set();
            } else {
                __keep_audio_nonsuspendable_event.reset();
            }

            // if (!drs->is_amplitude_overflow) {
            //     preset_next_frequency(drs);
            // }
            preset_next_frequency(drs);
            drs->next = std::make_unique<DriverRealtimeState>();
            drs = drs->next.get();

            __main_operation_semaphore.release();
        }
    }

    void Driver::main_operation_callback() {
        auto &drs = __drs;
        while (__keep_running_event.wait(5)) {
            if (!__keep_main_operation_nonsuspendable_event.wait(20)) {
                continue;
            }
            if (!__main_operation_semaphore.wait(20)) {
                continue;
            }

            if (begin_process(drs.get())) {
                {
                    MutexLock lock(__main_operation_mutex);

                    // auto n = drs->ongoing_fast_pscan ? static_cast<uint32_t>(std::log2(drs->total_points)) : static_cast<uint32_t>(std::log2(drs->points_per_channel));
                    auto n = static_cast<uint32_t>(std::log2(drs->points_per_channel));
                    auto temp_point_count = 1 << n;
                    if (drs->ongoing_fast_pscan) {
                        temp_point_count *= drs->total_points / drs->points_per_channel;
                    }

                    drs->window_coe = get_window_coe(__dcp.window);

                    if (drs->sampling_data_type == SamplingDataTypeEx::RM_FFT) {
                        if ((__dcp.frequency_mode == FrequencyMode::PScan || __dcp.frequency_mode == FrequencyMode::MPScan) && (__dcp.operation_media_type & MediaType::Scan) != MediaType::None) {
                            drs->is_fft_valid = true;
                            drs->temp_unary_r_fft_buffer = std::make_unique<float[]>(temp_point_count);
#ifdef Z702DX
                            // std::copy(reinterpret_cast<int32_t *>(drs->buffer.get()), reinterpret_cast<int32_t *>(drs->buffer.get()) + temp_point_count, drs->temp_unary_r_fft_buffer.get());
                            std::transform(reinterpret_cast<int32_t *>(drs->buffer.get()),
                                           reinterpret_cast<int32_t *>(drs->buffer.get()) + temp_point_count,
                                           drs->temp_unary_r_fft_buffer.get(),
                                           [](int32_t value) { return static_cast<float>(value) / 100.0f; });
#else
                            std::copy(reinterpret_cast<float *>(drs->buffer.get()), reinterpret_cast<float *>(drs->buffer.get()) + temp_point_count, drs->temp_unary_r_fft_buffer.get());
#endif
                        }
                    } else if (drs->sampling_data_type == SamplingDataTypeEx::DF_FFT) {
                        uint32_t data_fragment_index = 0;
                        drs->is_direction_finding_valid = false;
                        if (drs->ongoing_direction_finding && __selected_antenna) {
                            auto antenna_type = AntennaType::None;
                            __selected_antenna->get_antenna_type(antenna_type);
                            drs->cci = dynamic_cast<CCIExtension *>(__selected_antenna);
                            if (drs->cci && antenna_type == AntennaType::DirectionFinding) {
                                drs->is_direction_finding_valid = true;
                                uint32_t channel_count = 0;
                                drs->cci->get_antenna_input_channel_count(channel_count);
                                uint32_t antenna_elem_count = 0;
                                drs->cci->get_antenna_array_element_count(antenna_elem_count);
                                uint32_t dfind_character_count = 0;
                                drs->cci->get_character_count_per_angle_per_frequency(dfind_character_count);
                                uint32_t group_count = 0;
                                drs->cci->get_dfind_group_count(group_count);
                                if (!channel_count || channel_count != __sdr.get_rf_input_count() || !antenna_elem_count || !dfind_character_count || !group_count) {
                                    drs->is_direction_finding_valid = false;
                                } else {
                                    drs->channel_count = channel_count;
                                    drs->antenna_elem_count = antenna_elem_count;
                                    drs->dfind_character_count = dfind_character_count;
                                    drs->dfind_group_count = group_count;
                                    // align data-sampled from FPGA to channel and group in arm
                                    std::unique_ptr<uint8_t[]> temp_buffer(new uint8_t[drs->total_points * sizeof(std::complex<float>)]);
                                    for (uint32_t i = 0; i < group_count; ++i) {
                                        for (uint32_t j = 0; j < channel_count; ++j) {
                                            std::memcpy(reinterpret_cast<std::complex<float> *>(temp_buffer.get()) + i * channel_count * drs->points_per_channel + j * drs->points_per_channel, reinterpret_cast<std::complex<float> *>(drs->buffer.get()) + j * group_count * drs->points_per_channel + i * drs->points_per_channel, drs->points_per_channel * sizeof(std::complex<float>));
                                        }
                                    }
                                    drs->buffer = std::move(temp_buffer);

                                    // get direction finding fft buffer for multiple channels with multiple groups
                                    drs->temp_compound_c_fft_buffer = std::make_unique<std::complex<float>[]>(drs->total_points);
                                    std::copy(reinterpret_cast<std::complex<float> *>(drs->buffer.get()), reinterpret_cast<std::complex<float> *>(drs->buffer.get()) + drs->total_points, drs->temp_compound_c_fft_buffer.get());
                                }
                                data_fragment_index = __dcp.measure_dfind_spectrum_output_index >= channel_count * group_count ? 0 : __dcp.measure_dfind_spectrum_output_index;
                            }
                        }

                        if ((__dcp.frequency_mode == FrequencyMode::Fixed && (__dcp.operation_media_type & MediaType::DFPan) == MediaType::None && (__dcp.operation_media_type & MediaType::Spectrum) != MediaType::None)) {
                            drs->is_fft_valid = true;
                            drs->temp_unary_c_fft_buffer = std::make_unique<std::complex<float>[]>(temp_point_count);
                            auto data_offset_in_buffer = reinterpret_cast<std::complex<float> *>(drs->buffer.get()) + (drs->points_per_channel * data_fragment_index);
                            std::copy(data_offset_in_buffer, data_offset_in_buffer + temp_point_count, drs->temp_unary_c_fft_buffer.get());
                        }

                    } else if (drs->sampling_data_type == SamplingDataTypeEx::IQ) {
                        uint32_t data_fragment_index = 0;
                        drs->is_direction_finding_valid = false;

                        if (drs->ongoing_direction_finding && __selected_antenna) {
                            auto antenna_type = AntennaType::None;
                            __selected_antenna->get_antenna_type(antenna_type);
                            drs->cci = dynamic_cast<CCIExtension *>(__selected_antenna);
                            if (drs->cci && antenna_type == AntennaType::DirectionFinding) {
                                drs->is_direction_finding_valid = true;
                                uint32_t channel_count = 0;
                                drs->cci->get_antenna_input_channel_count(channel_count);
                                uint32_t antenna_elem_count = 0;
                                drs->cci->get_antenna_array_element_count(antenna_elem_count);
                                uint32_t dfind_character_count = 0;
                                drs->cci->get_character_count_per_angle_per_frequency(dfind_character_count);
                                uint32_t group_count = 0;
                                drs->cci->get_dfind_group_count(group_count);
                                if (!channel_count || channel_count != __sdr.get_rf_input_count() || !antenna_elem_count || !dfind_character_count || !group_count) {
                                    drs->is_direction_finding_valid = false;
                                } else {
                                    drs->channel_count = channel_count;
                                    drs->antenna_elem_count = antenna_elem_count;
                                    drs->dfind_character_count = dfind_character_count;
                                    drs->dfind_group_count = group_count;
                                    // align data-sampled from FPGA to channel and grouped in arm
                                    std::unique_ptr<uint8_t[]> temp_buffer(new uint8_t[drs->total_points * sizeof(std::complex<int16_t>)]);
                                    for (uint32_t i = 0; i < group_count; ++i) {
                                        for (uint32_t j = 0; j < channel_count; ++j) {
                                            std::memcpy(reinterpret_cast<std::complex<int16_t> *>(temp_buffer.get()) + i * channel_count * drs->points_per_channel + j * drs->points_per_channel, reinterpret_cast<std::complex<int16_t> *>(drs->buffer.get()) + j * group_count * drs->points_per_channel + i * drs->points_per_channel, drs->points_per_channel * sizeof(std::complex<int16_t>));
                                        }
                                    }
                                    drs->buffer = std::move(temp_buffer);

                                    // static std::ofstream *outfile = nullptr;
                                    // if (!outfile) {
                                    //     outfile = new std::ofstream("data.bin", std::ios::out | std::ios::binary | std::ios::app);
                                    // }

                                    // if (outfile){
                                    //     outfile->write(reinterpret_cast<char *>(drs->buffer.get()), drs->total_points * sizeof(std::complex<int16_t>));
                                    // }

                                    // remove invalid points
                                    if (drs->invalid_points_per_channel > 0 && drs->points_per_channel > drs->invalid_points_per_channel) {
                                        for (uint32_t index = 0; index < drs->total_points; index += drs->points_per_channel) {
                                            std::memset(reinterpret_cast<std::complex<int16_t> *>(drs->buffer.get()) + index, 0, drs->invalid_points_per_channel * sizeof(std::complex<int16_t>));
                                        }
                                    }

                                    // get direction finding fft buffer for multiple channels with multiple groups
                                    drs->window_buffer = std::make_unique<float[]>(temp_point_count);
                                    drs->window_coe = get_window(drs->window_buffer.get(), temp_point_count, __dcp.window);
                                    drs->temp_compound_c_fft_buffer = std::make_unique<std::complex<float>[]>(drs->total_points);
                                    for (uint32_t index = 0; index < group_count * channel_count * drs->points_per_channel; index += drs->points_per_channel) {
                                        if (!get_data_framed_with_window(drs->temp_compound_c_fft_buffer.get() + index, reinterpret_cast<std::complex<int16_t> *>(drs->buffer.get()) + index, drs->window_buffer.get(), temp_point_count)) {
                                            drs->is_direction_finding_valid = false;
                                            break;
                                        }
                                        fft<float>(reinterpret_cast<float *>(drs->temp_compound_c_fft_buffer.get() + index), temp_point_count * 2);
                                    }
                                }
                                data_fragment_index = __dcp.measure_dfind_spectrum_output_index >= channel_count * group_count ? 0 : __dcp.measure_dfind_spectrum_output_index;
                            }
                        }

                        if ((__dcp.frequency_mode == FrequencyMode::Fixed && (__dcp.operation_media_type & MediaType::DFPan) == MediaType::None && (__dcp.operation_media_type & MediaType::Spectrum) != MediaType::None) ||
                            ((__dcp.frequency_mode == FrequencyMode::PScan || __dcp.frequency_mode == FrequencyMode::MPScan) && (__dcp.operation_media_type & MediaType::Scan) != MediaType::None)) {

                            drs->window_buffer = std::make_unique<float[]>(temp_point_count);
                            drs->window_coe = get_window(drs->window_buffer.get(), temp_point_count, __dcp.window);

                            drs->temp_unary_c_fft_buffer = std::make_unique<std::complex<float>[]>(temp_point_count);
                            auto data_offset_in_buffer = reinterpret_cast<std::complex<int16_t> *>(drs->buffer.get()) + (drs->points_per_channel * data_fragment_index);
                            if (get_data_framed_with_window(drs->temp_unary_c_fft_buffer.get(), data_offset_in_buffer, drs->window_buffer.get(), temp_point_count)) {
                                drs->is_fft_valid = true;
                            } else {
                                drs->is_fft_valid = false;
                            }
                            fft<float>(reinterpret_cast<float *>(drs->temp_unary_c_fft_buffer.get()), temp_point_count * 2);
                        }
                    }

                    //  process data handlers
                    std::vector<std::future<void>> futures;
                    for (const auto &dph : __dph) {
                        // process data handler in parallel
                        futures.emplace_back(std::async(std::launch::async, dph, drs.get()));
                    }
                    for (auto &f : futures) {
                        f.get();
                    }
                }
                end_process(drs.get());
            }
            drs = std::move(drs->next);
            __main_sampling_semaphore.release();
        }
    }

    void Driver::ddc_processing_callback(uint32_t ddc_start_index, uint32_t ddc_end_index) {
        if (ddc_start_index < 0 || ddc_end_index > MAX_DDC_COUNT || ddc_start_index > ddc_end_index) {
            return;
        }

        uint32_t point_count = FIXED_IFPAN_COUNT;
        auto iq_buffer = std::make_unique<std::complex<int16_t>[]>(point_count);
        std::memset(iq_buffer.get(), 0, point_count * sizeof(std::complex<int16_t>));
        auto audio_buffer = std::make_unique<int16_t[]>(point_count);
        std::memset(audio_buffer.get(), 0, point_count * sizeof(int16_t));
        auto window = std::make_unique<float[]>(point_count);
        std::memset(window.get(), 0, point_count * sizeof(float));
        auto spectrum = std::make_unique<std::complex<float>[]>(point_count);
        std::memset(spectrum.get(), 0, point_count * sizeof(std::complex<float>));

        auto package_length = sizeof(RawDataHeader) +
                              sizeof(RawData) +
                              sizeof(RawAudio) + sizeof(int16_t) * MAX_SAMPLING_COUNT +
                              sizeof(RawData) +
                              sizeof(RawSpectrum) + sizeof(int16_t) * MAX_SAMPLING_COUNT;
        auto ddc_buffer_front = std::make_unique<uint8_t[]>(package_length);
        auto ddc_header = reinterpret_cast<RawDataHeader *>(ddc_buffer_front.get());
        ddc_header->version = sizeof(RawDataHeader);

        while (__keep_running_event.wait(5)) {
            if (!__keep_ddc_nonsuspendable_event.wait(20) || !__ddc_data_stream) {
                for (uint32_t index = ddc_start_index; index < ddc_end_index++; index) {
                    __ddc_sdr[index]->stop();
                }
                continue;
            }

            for (uint32_t index = ddc_start_index; index < ddc_end_index++; index) {
                DDCControlParameter ddc;
                {
                    MutexLock lock(__control_parameter_mutex);
                    ddc = __dcp.ddc_control_parameter[index];
                    if (!ddc.enabled || std::fabs(ddc.frequency - __dcp.frequency) > ddc.bandwidth / 2) {
                        continue;
                    }
                }

                auto &ddc_sdr = __ddc_sdr[index];
                uint64_t sampling_rate;
                if (!ddc_sdr->get_sampling_rate(sampling_rate)) {
                    continue;
                }
                ddc_sdr->set_data_count(point_count);
                ddc_sdr->set_sampling_mode(SamplingMode::Continuous);
                if (!ddc_sdr->start()) {
                    continue;
                }
                uint32_t buffer_size = 0;
                if (!ddc_sdr->capture_data(reinterpret_cast<uint8_t *>(iq_buffer.get()), point_count, buffer_size, SamplingDataType::IQ)) {
                    continue;
                }

                MediaType media_type = MediaType::None;
                {
                    MutexLock lock(__control_parameter_mutex);
                    media_type = __dcp.operation_media_type;
                }

                ddc_header->data_count = 0;
                auto ddc_buffer_rear = ddc_buffer_front.get() + sizeof(RawDataHeader);
                auto raw_data = reinterpret_cast<RawData *>(ddc_buffer_rear);

                if ((media_type & MediaType::Audio) != MediaType::None &&
                    (ddc.demodulation == Demodulation::LSB || ddc.demodulation == Demodulation::USB || ddc.demodulation == Demodulation::AM || ddc.demodulation == Demodulation::FM) &&
                    sampling_rate >= MIN_BASEBAND_SAMPINGRATE_FOR_AUDIO &&
                    sampling_rate <= MAX_BASEBAND_SAMPINGRATE_FOR_AUDIO) {

                    std::complex<int16_t> temp_iq(0, 0);
                    std::complex<int16_t> iq0(__dap.ddc_fm_raw_iq_point[index]);
                    std::complex<int16_t> iq1(0, 0);
                    auto x = 0.0;

                    switch (ddc.demodulation) {
                    case Demodulation::LSB:
                    case Demodulation::USB:
                    case Demodulation::AM:
                        for (uint32_t i = 0; i < point_count; i++) {
                            temp_iq = iq_buffer[i];
                            audio_buffer[i] = static_cast<int16_t>(std::sqrt(temp_iq.real() * temp_iq.real() + temp_iq.imag() * temp_iq.imag()) * 256);
                        }
                        break;
                    case Demodulation::FM:
                        for (uint32_t i = 0; i < point_count; i++) {
                            iq1 = iq_buffer[i];
                            x = (iq0.real() * iq1.imag() - iq1.real() * iq0.imag()) / ((iq1.real() * iq1.real() + iq1.imag() * iq1.imag()) * 1.0 + 1);
                            audio_buffer[i] = static_cast<int16_t>(x * 8192);
                            iq0 = iq1;
                        }
                        __dap.ddc_fm_raw_iq_point[index] = iq0;
                        break;
                    default:
                        break;
                    }

                    // for (uint32_t i = 0; i < point_count; i++) {
                    //     __dap.ddc_fir256_buffer[index][FIXED_FIR_COUNT - 1] = audio_buffer[i];
                    //     x = 0;
                    //     for (auto j = 0; j < FIXED_FIR_COUNT; ++j) {
                    //         x += __dap.ddc_fir256_buffer[index][j] * fir256_coefficients[j];
                    //     }
                    //     std::memcpy(__dap.ddc_fir256_buffer[index].get(), __dap.ddc_fir256_buffer[index].get() + 1, (FIXED_FIR_COUNT - 1) * sizeof(float));
                    //     audio_buffer[i] = static_cast<int16_t>(x);
                    // }

                    raw_data->tag = static_cast<uint32_t>(MediaType::Audio);
                    raw_data->version = sizeof(RawAudio);
                    raw_data->timestamp_seconds = __drs->system_timestamp_seconds;
                    raw_data->timestamp_nanoseconds = __drs->system_timestamp_nanoseconds;
                    raw_data->ddc_count = __dcp.ddc_count;
                    raw_data->ddc_index = index;
                    raw_data->size = sizeof(RawData) + sizeof(RawAudio) + sizeof(int16_t) * point_count;

                    auto audio = reinterpret_cast<RawAudio *>(raw_data->data);
                    audio->audio_format = AudioFormat::PCM;
                    audio->sampling_rate = sampling_rate;
                    audio->channel_count = 1;
                    audio->bytes_per_second = static_cast<uint32_t>(sampling_rate) * 2;
                    audio->block_align = 2;
                    audio->bits_per_sample = 16;
                    audio->data_count = point_count * sizeof(int16_t);
                    std::memcpy(audio->data_collection, audio_buffer.get(), audio->data_count);

                    ddc_header->data_count++;
                    ddc_buffer_rear += raw_data->size;
                }

                if ((__dcp.operation_media_type & MediaType::Spectrum) != MediaType::None) {
                    auto n = static_cast<int32_t>(std::log2(point_count));
                    auto temp_point_count = 1 << n;
                    uint64_t bandwidth;
                    if (ddc_sdr->get_bandwidth(bandwidth)) {
                        continue;
                    }
                    auto spectrum_point_count = static_cast<uint32_t>(1.0 * temp_point_count * bandwidth / sampling_rate + 0.5);
                    auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;

                    raw_data->tag = static_cast<uint32_t>(MediaType::Spectrum);
                    raw_data->version = sizeof(RawSpectrum);
                    raw_data->timestamp_seconds = __drs->system_timestamp_seconds;
                    raw_data->timestamp_nanoseconds = __drs->system_timestamp_nanoseconds;
                    raw_data->ddc_count = __dcp.ddc_count;
                    raw_data->ddc_index = index;
                    raw_data->size = sizeof(RawData) + sizeof(RawSpectrum) + sizeof(int16_t) * spectrum_point_count;

                    auto spectrum_data = reinterpret_cast<RawSpectrum *>(raw_data->data);
                    spectrum_data->frequency = __dcp.ddc_control_parameter[index].frequency;
                    spectrum_data->bandwidth = __dcp.ddc_control_parameter[index].bandwidth;
                    spectrum_data->attenuation = 0;
                    spectrum_data->data_count = spectrum_point_count;

                    auto window_coe = get_window(window.get(), point_count, __dcp.window);
                    if (!get_data_framed_with_window(spectrum.get(), iq_buffer.get(), window.get(), point_count)) {
                        continue;
                    }
                    fft<float>(reinterpret_cast<float *>(spectrum.get()), spectrum_point_count * 2);
                    window_coe += static_cast<float>(-20 * std::log10(point_count));
                    for (uint32_t i = 0; i < spectrum_point_count; ++i) {
                        spectrum_data->data_collection[i] = static_cast<int16_t>((10 * std::log10(std::norm(spectrum[(i + spectrum_start_index) % point_count])) + window_coe) * 10);
                    }

                    ddc_header->data_count++;
                    ddc_buffer_rear += raw_data->size;
                }

                auto size = ddc_buffer_rear - ddc_buffer_front.get();
                MutexLock lock(__ddc_processing_mutex);
                if (size && __ddc_data_stream) {
                    uint32_t bytes_sent = 0;
                    __ddc_data_stream->write(ddc_buffer_front.get(), static_cast<uint32_t>(size), bytes_sent);
                }
            }
        }
    }

    void Driver::audio_demodulating_callback(uint32_t index) {
        auto &ddc_sdr = __ddc_sdr[index];

        auto audio_buffer_front = std::make_unique<uint8_t[]>(MAX_STREAMED_DATA_SIZE);
        std::memset(audio_buffer_front.get(), 0, sizeof(uint8_t) * MAX_STREAMED_DATA_SIZE);

        auto points_per_channel = FIXED_SAMPING_COUNT_FOR_AUDIO;
        auto buffer_for_ddc = std::make_unique<uint8_t[]>(points_per_channel * sizeof(std::complex<int16_t>));
        std::memset(buffer_for_ddc.get(), 0, points_per_channel * sizeof(std::complex<int16_t>));

        auto header = reinterpret_cast<RawDataHeader *>(audio_buffer_front.get());
        header->version = sizeof(RawDataHeader);
        header->data_count = 0;
        auto audio_buffer_rear = audio_buffer_front.get() + sizeof(RawDataHeader);

        while (__keep_running_event.wait(5)) {
            if (!__keep_audio_nonsuspendable_event.wait(20) || !__audio_data_stream) {
                ddc_sdr->stop();
                continue;
            }
            uint64_t bandwidth;
            ddc_sdr->get_bandwidth(bandwidth);
            {
                MutexLock lock(__control_parameter_mutex);
                if (bandwidth != __dcp.demodulation_bandwidth) {
                    ddc_sdr->stop();
                }
                if (__dcp.demodulation_bandwidth > MAX_DEMODULATION_BANDWIDTH) {
                    __dcp.demodulation_bandwidth = MAX_DEMODULATION_BANDWIDTH;
                }
                ddc_sdr->set_bandwidth(__dcp.demodulation_bandwidth);
            }
            ddc_sdr->set_frequency(0);
            uint64_t sampling_rate_for_ddc;
            ddc_sdr->get_sampling_rate(sampling_rate_for_ddc);
            if (sampling_rate_for_ddc < MIN_BASEBAND_SAMPINGRATE_FOR_AUDIO || sampling_rate_for_ddc > MAX_BASEBAND_SAMPINGRATE_FOR_AUDIO) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                continue;
            }
            ddc_sdr->set_data_count(points_per_channel);
            ddc_sdr->set_sampling_mode(SamplingMode::Continuous);
            if (!ddc_sdr->start()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                continue;
            }
            uint32_t buffer_size;
            if (!ddc_sdr->capture_data(buffer_for_ddc.get(), points_per_channel, buffer_size, SamplingDataType::IQ)) {
                continue;
            }
            auto buffer = __dap.audio_buffer.get();
            auto &data_count = __dap.valid_audio_data_count;
            auto temp_buffer = reinterpret_cast<std::complex<int16_t> *>(buffer_for_ddc.get());

            ddc_sdr->get_bandwidth(bandwidth);
            if (get_low_pass_fir_coefficients(fir256_coefficients, FIXED_FIR_COUNT, bandwidth, sampling_rate_for_ddc)) {
                std::memset(__dap.fir256_c_buffer.get(), 0, FIXED_FIR_COUNT * sizeof(std::complex<int16_t>));
                uint32_t index = 0;
                for (uint32_t i = 0; i < points_per_channel; ++i) {
                    __dap.fir256_c_buffer[index] = temp_buffer[i];

                    std::complex<double> x(0, 0);
                    for (uint32_t j = 0; j < FIXED_FIR_COUNT; ++j) {
                        uint32_t circular_index = (index + j) % FIXED_FIR_COUNT;
                        x += std::complex<double>(fir256_coefficients[j] * __dap.fir256_c_buffer[circular_index].real(), fir256_coefficients[j] * __dap.fir256_c_buffer[circular_index].imag());
                    }

                    temp_buffer[i] = x;
                    index = (index + 1) % FIXED_FIR_COUNT;
                }
            }

            std::complex<int16_t> temp_iq(0, 0);
            std::complex<int16_t> iq0(__dap.fm_raw_iq_point);
            std::complex<int16_t> iq1(0, 0);
            auto x = 0.0;
            switch (__dcp.demodulation) {
            case Demodulation::LSB:
            case Demodulation::USB:
            case Demodulation::AM:
                for (uint32_t index = 0; index < points_per_channel; ++index) {
                    temp_iq = temp_buffer[index];
                    buffer[data_count++] = static_cast<int16_t>(std::sqrt(temp_iq.real() * temp_iq.real() + temp_iq.imag() * temp_iq.imag()) * 256);
                }
                break;
            case Demodulation::FM:
                for (uint32_t index = 0; index < points_per_channel; ++index) {
                    iq1 = temp_buffer[index];
                    x = (iq0.real() * iq1.imag() - iq1.real() * iq0.imag()) / ((iq1.real() * iq1.real() + iq1.imag() * iq1.imag()) * 1.0 + 1);
                    buffer[data_count++] = static_cast<int16_t>(x * 8192);
                    iq0 = iq1;
                }
                __dap.fm_raw_iq_point = iq0;
                break;
            default:
                continue;
            }

            if (__dap.valid_audio_data_count + points_per_channel < MAX_SAMPLING_COUNT) {
                continue;
            }

            // if (get_low_pass_fir_coefficients(fir256_coefficients, FIXED_FIR_COUNT, 8000, sampling_rate_for_ddc)) {
            //     std::memset(__dap.fir256_buffer.get(), 0, FIXED_FIR_COUNT * sizeof(float));
            //     uint32_t index = 0;
            //     for (uint32_t i = 0; i < points_per_channel; ++i) {
            //         __dap.fir256_buffer[index] = buffer[i];
            //         x = 0.0;
            //         for (auto j = 0; j < FIXED_FIR_COUNT; ++j) {
            //             // Calculate the correct index considering the circular buffer
            //             uint32_t circular_index = (index + j) % FIXED_FIR_COUNT;
            //             x += __dap.fir256_buffer[circular_index] * fir256_coefficients[j];
            //         }
            //         buffer[i] = static_cast<int16_t>(x);
            //         index = (index + 1) % FIXED_FIR_COUNT; // Move the index in the circular buffer
            //     }
            // }

            auto raw_data = reinterpret_cast<RawData *>(audio_buffer_rear);
            raw_data->tag = static_cast<uint32_t>(MediaType::Audio);
            raw_data->version = sizeof(RawAudio);
            raw_data->timestamp_seconds = __drs->system_timestamp_seconds;
            raw_data->timestamp_nanoseconds = __drs->system_timestamp_nanoseconds;
            raw_data->ddc_count = 0;
            raw_data->ddc_index = 0;
            raw_data->size = sizeof(RawData) + sizeof(RawAudio) + sizeof(int16_t) * data_count;

            auto audio_data = reinterpret_cast<RawAudio *>(raw_data->data);
            audio_data->audio_format = AudioFormat::PCM;
            audio_data->sampling_rate = sampling_rate_for_ddc;
            audio_data->channel_count = 1;
            audio_data->bytes_per_second = static_cast<uint32_t>(sampling_rate_for_ddc * 2);
            audio_data->block_align = 2;
            audio_data->bits_per_sample = 16;
            audio_data->data_count = data_count * sizeof(int16_t);
            std::memcpy(audio_data->data_collection, buffer, audio_data->data_count);

            auto header = reinterpret_cast<RawDataHeader *>(audio_buffer_front.get());
            header->data_count++;
            audio_buffer_rear += raw_data->size;
            auto size = audio_buffer_rear - audio_buffer_front.get();
            if (size > sizeof(RawDataHeader)) {
                uint32_t bytes_sent = 0;
                __audio_data_stream->write(audio_buffer_front.get(), static_cast<uint32_t>(size), bytes_sent);
                header->data_count = 0;
                audio_buffer_rear = audio_buffer_front.get() + sizeof(RawDataHeader);
            }
            data_count = 0;
        }
    }

    bool Driver::begin_process(DriverRealtimeState *drs) {
        if (drs->counter != __dss.counter || drs->is_amplitude_overflow) {
            return false;
        }

        if (!__dsd.if_buffer_front) {
            __dsd.if_buffer_front = std::make_unique<uint8_t[]>(MAX_STREAMED_DATA_SIZE);
            std::memset(__dsd.if_buffer_front.get(), 0, sizeof(uint8_t) * MAX_STREAMED_DATA_SIZE);
        }
        auto header = reinterpret_cast<RawDataHeader *>(__dsd.if_buffer_front.get());
        header->version = sizeof(RawDataHeader);
        header->data_count = 0;
        __dsd.if_buffer_rear = __dsd.if_buffer_front.get() + sizeof(RawDataHeader);

        // if (!__dsd.audio_buffer_front) {
        //     __dsd.audio_buffer_front = std::make_unique<uint8_t[]>(MAX_STREAMED_DATA_SIZE);
        //     std::memset(__dsd.audio_buffer_front.get(), 0, sizeof(uint8_t) * MAX_STREAMED_DATA_SIZE);
        // }
        // header = reinterpret_cast<RawDataHeader *>(__dsd.audio_buffer_front.get());
        // header->version = sizeof(RawDataHeader);
        // header->data_count = 0;
        // __dsd.audio_buffer_rear = __dsd.audio_buffer_front.get() + sizeof(RawDataHeader);

        if (!__dsd.measure_buffer_front) {
            __dsd.measure_buffer_front = std::make_unique<uint8_t[]>(MAX_STREAMED_DATA_SIZE);
            std::memset(__dsd.measure_buffer_front.get(), 0, sizeof(uint8_t) * MAX_STREAMED_DATA_SIZE);
        }
        header = reinterpret_cast<RawDataHeader *>(__dsd.measure_buffer_front.get());
        header->version = sizeof(RawDataHeader);
        header->data_count = 0;
        __dsd.measure_buffer_rear = __dsd.measure_buffer_front.get() + sizeof(RawDataHeader);

        if (!__dsd.scan_buffer_front) {
            __dsd.scan_buffer_front = std::make_unique<uint8_t[]>(MAX_STREAMED_DATA_SIZE);
            std::memset(__dsd.scan_buffer_front.get(), 0, sizeof(uint8_t) * MAX_STREAMED_DATA_SIZE);
        }
        header = reinterpret_cast<RawDataHeader *>(__dsd.scan_buffer_front.get());
        header->version = sizeof(RawDataHeader);
        header->data_count = 0;
        __dsd.scan_buffer_rear = __dsd.scan_buffer_front.get() + sizeof(RawDataHeader);

        return true;
    }

    bool Driver::end_process(DriverRealtimeState *drs) {
        uint32_t bytes_sent = 0;

        std::size_t size = __dsd.if_buffer_rear - __dsd.if_buffer_front.get();
        if (size > sizeof(RawDataHeader)) {
            __if_data_stream->write(__dsd.if_buffer_front.get(), static_cast<uint32_t>(size), bytes_sent);
        }

        // size = __dsd.audio_buffer_rear - __dsd.audio_buffer_front.get();
        // if (size > sizeof(RawDataHeader)) {
        //     __audio_data_stream->write(__dsd.audio_buffer_front.get(), static_cast<uint32_t>(size), bytes_sent);
        // }

        size = __dsd.measure_buffer_rear - __dsd.measure_buffer_front.get();
        if (size > sizeof(RawDataHeader)) {
            __measure_data_stream->write(__dsd.measure_buffer_front.get(), static_cast<uint32_t>(size), bytes_sent);
        }

        size = __dsd.scan_buffer_rear - __dsd.scan_buffer_front.get();
        if (size > sizeof(RawDataHeader)) {
            __scan_data_stream->write(__dsd.scan_buffer_front.get(), static_cast<uint32_t>(size), bytes_sent);
        }

        MutexLock cpm_lock(__control_parameter_mutex);
        if (drs->timestamp >= __dss.next_dfind_timestamp && __dcp.frequency_mode == FrequencyMode::Fixed && (__dcp.operation_media_type & MediaType::DFind) != MediaType::None) {
            __dss.next_dfind_timestamp = drs->timestamp + std::chrono::milliseconds(__dcp.measure_dfind_average_time);
        }

        return true;
    }

    bool Driver::process_iq(DriverRealtimeState *drs) {
        if (!__if_data_stream ||
            (__dcp.operation_media_type & MediaType::IQ) == MediaType::None ||
            (__dcp.operation_media_type & MediaType::TDOA) != MediaType::None ||
            __dcp.frequency_mode != FrequencyMode::Fixed ||
            drs->sampling_data_type != SamplingDataTypeEx::IQ) {
            return false;
        }

        auto raw_data = reinterpret_cast<RawData *>(__dsd.if_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::IQ);
        raw_data->version = sizeof(RawIQ);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;

        auto iq_data = reinterpret_cast<RawIQ *>(raw_data->data);
        iq_data->frequency = drs->frequency;
        iq_data->bandwidth = drs->bandwidth;
        iq_data->sampling_rate = drs->sampling_rate;
        iq_data->attenuation = drs->attenuation;

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.if_buffer_front.get());

        auto total_size = drs->total_points + sizeof(std::complex<int16_t>);
        uint32_t index = 0;
        uint32_t bytes_sent = 0;
        if (total_size > MAX_IQ_SIZE) {
            auto number = header->data_count;
            header->data_count = 1;
            while (total_size > MAX_IQ_SIZE) {
                raw_data->size = sizeof(RawData) + sizeof(RawIQ) + MAX_IQ_SIZE;
                iq_data->data_count = MAX_IQ_SIZE / sizeof(std::complex<int16_t>);
                std::memcpy(iq_data->data_collection, drs->buffer.get() + index, MAX_IQ_SIZE);
                __if_data_stream->write(__dsd.if_buffer_front.get(), sizeof(RawData) + raw_data->size, bytes_sent);
                total_size -= MAX_IQ_SIZE;
                index += MAX_IQ_SIZE;
            }
            header->data_count = number;
        }
        raw_data->size = static_cast<uint32_t>(sizeof(RawData) + sizeof(RawIQ) + total_size);
        iq_data->data_count = static_cast<uint32_t>(total_size / sizeof(std::complex<int16_t>));
        std::memcpy(iq_data->data_collection, drs->buffer.get() + index, total_size);

        header->data_count++;
        __dsd.if_buffer_rear += raw_data->size;

        return true;
    }

    bool Driver::process_tdoa(DriverRealtimeState *drs) {
        if (!drs->ongoing_tdoa ||
            !__if_data_stream ||
            (__dcp.operation_media_type & MediaType::TDOA) == MediaType::None ||
            __dcp.frequency_mode != FrequencyMode::Fixed ||
            drs->sampling_data_type != SamplingDataTypeEx::IQ) {
            return false;
        }

        auto raw_data = reinterpret_cast<RawData *>(__dsd.if_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::TDOA);
        raw_data->version = sizeof(RawTDOA);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;

        auto tdoa_data = reinterpret_cast<RawTDOA *>(raw_data->data);
        tdoa_data->timestamp_seconds = drs->gps_timestamp_seconds;
        tdoa_data->timestamp_nanoseconds = drs->gps_timestamp_nanoseconds;
        tdoa_data->frequency = drs->frequency;
        tdoa_data->bandwidth = drs->bandwidth;
        tdoa_data->sampling_rate = drs->sampling_rate;
        tdoa_data->attenuation = drs->attenuation;

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.if_buffer_front.get());

        auto total_size = drs->total_points + sizeof(std::complex<int16_t>);
        uint32_t index = 0;
        uint32_t bytes_sent = 0;
        if (total_size > MAX_TDOA_SIZE) {
            auto number = header->data_count;
            header->data_count = 1;
            while (total_size > MAX_TDOA_SIZE) {
                raw_data->size = sizeof(RawData) + sizeof(RawTDOA) + MAX_TDOA_SIZE;
                tdoa_data->data_count = MAX_TDOA_SIZE / sizeof(std::complex<int16_t>);
                std::memcpy(tdoa_data->data_collection, drs->buffer.get() + index, MAX_TDOA_SIZE);
                __if_data_stream->write(__dsd.if_buffer_front.get(), sizeof(RawDataHeader) + raw_data->size, bytes_sent);
                total_size -= MAX_TDOA_SIZE;
                index += MAX_TDOA_SIZE;
            }
            header->data_count = number;
        }

        raw_data->size = static_cast<uint32_t>(sizeof(RawData) + sizeof(RawTDOA) + total_size);
        tdoa_data->data_count = static_cast<uint32_t>(total_size / sizeof(std::complex<int16_t>));
        std::memcpy(tdoa_data->data_collection, drs->buffer.get() + index, total_size);

        header->data_count++;
        __dsd.if_buffer_rear += raw_data->size;

        return true;
    }

    bool Driver::process_level(DriverRealtimeState *drs) {
        if (!__measure_data_stream ||
            (__dcp.operation_media_type & MediaType::Level) == MediaType::None ||
            ((__dcp.frequency_mode == FrequencyMode::FScan || __dcp.frequency_mode == FrequencyMode::MScan) && (!__dcp.measure_squelch || drs->average_level < __dcp.measure_threshold)) ||
            __dcp.frequency_mode == FrequencyMode::PScan ||
            __dcp.frequency_mode == FrequencyMode::MPScan ||
            __dcp.frequency_mode == FrequencyMode::DFScan ||
            drs->sampling_data_type != SamplingDataTypeEx::IQ) {
            return false;
        }

        // auto level = get_average_level(reinterpret_cast<int16_t *>(drs->buffer.get()), drs->points_per_channel * 2);
        auto level = drs->average_level;
        switch (__dcp.measure_detection) {
        case Detection::Fast:
            __dap.level_sum = level;
            __dap.level_counter = 1;
            break;
        case Detection::Peak:
            if (level > __dap.level_sum || __dap.level_counter == 0) {
                __dap.level_sum = level;
                __dap.level_counter = 1;
            }
            break;
        case Detection::Average:
            __dap.level_sum += level;
            __dap.level_counter++;
            break;
        case Detection::Valley:
            if (level < __dap.level_sum || __dap.level_counter == 0) {
                __dap.level_sum = level;
                __dap.level_counter = 1;
            }
            break;
        case Detection::RMS:
            __dap.level_sum += level * level;
            __dap.level_counter++;
            break;
        }

        if (drs->ongoing_measuring) {
            return false;
        }

        if (__dcp.measure_detection == Detection::RMS) {
            __dap.level_sum = std::sqrt(__dap.level_sum / __dap.level_counter);
            __dap.level_counter = 1;
        }

        level = __dap.level_sum / __dap.level_counter + drs->attenuation + drs->calibrated_level_of_current_frequency;

        {
            MutexLock lock(__measure_buffer_mutex);

            auto raw_data = reinterpret_cast<RawData *>(__dsd.measure_buffer_rear);
            raw_data->tag = static_cast<uint32_t>(MediaType::Level);
            raw_data->version = sizeof(RawLevel);
            raw_data->timestamp_seconds = drs->system_timestamp_seconds;
            raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
            raw_data->ddc_count = 0;
            raw_data->ddc_index = 0;
            raw_data->size = sizeof(RawData) + sizeof(RawLevel);

            auto level_data = reinterpret_cast<RawLevel *>(raw_data->data);
            level_data->frequency = drs->frequency;
            level_data->bandwidth = drs->bandwidth;
            level_data->attenuation = drs->attenuation;
            level_data->data = static_cast<int16_t>(level * 10);
            level_data->factor = 0;

            auto header = reinterpret_cast<RawDataHeader *>(__dsd.measure_buffer_front.get());
            header->data_count++;
            __dsd.measure_buffer_rear += raw_data->size;
        }

        if (__dcp.calibrated_level) {
            auto radio_frequency_mode = RadioFrequencyMode::Normal;
            __sdr.get_radio_frequency_mode(radio_frequency_mode);
            // TODO: TBD, not implemented yet
        }

        __dap.level_sum = 0;
        __dap.level_counter = 0;

        return true;
    }

    bool Driver::process_spectrum(DriverRealtimeState *drs) {
        if (!__measure_data_stream ||
            !drs->is_fft_valid ||
            (__dcp.operation_media_type & MediaType::Spectrum) == MediaType::None ||
            (__dcp.operation_media_type & MediaType::DFPan) != MediaType::None ||
            ((__dcp.frequency_mode == FrequencyMode::FScan || __dcp.frequency_mode == FrequencyMode::MScan) && (!__dcp.measure_squelch || drs->average_level < __dcp.measure_threshold)) ||
            __dcp.frequency_mode == FrequencyMode::PScan ||
            __dcp.frequency_mode == FrequencyMode::MPScan ||
            __dcp.frequency_mode == FrequencyMode::DFScan) {
            return false;
        }

        auto n = static_cast<uint32_t>(std::log2(drs->points_per_channel));
        auto temp_point_count = 1 << n;

        // auto window_coe = get_window(__dap.window_buffer.get(), temp_point_count, __dcp.window);
        // if (!get_data_framed_with_window(__dap.temp_unary_c_fft_buffer.get(), drs->buffer.get(), __dap.window_buffer.get(), temp_point_count)) {
        //     return false;
        // }
        // fft<float>(reinterpret_cast<float *>(__dap.temp_unary_c_fft_buffer.get()), temp_point_count * 2);
        switch (__dcp.measure_detection) {
        case Detection::Fast:
            for (auto index = 0; index < temp_point_count; ++index) {
                // __dap.spectrum_buffer[index] = std::log10(std::norm(__dap.temp_unary_c_fft_buffer[index]));
                __dap.spectrum_buffer[index] = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
            }
            __dap.spectrum_counter = 1;
            break;
        case Detection::Peak:
            if (__dap.spectrum_counter == 0) {
                for (auto index = 0; index < temp_point_count; ++index) {
                    // __dap.spectrum_buffer[index] = std::log10(std::norm(__dap.temp_unary_c_fft_buffer[index]));
                    __dap.spectrum_buffer[index] = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
                }
                __dap.spectrum_counter = 1;
            } else {
                for (auto index = 0; index < temp_point_count; ++index) {
                    // auto temp = std::log10(std::norm(__dap.temp_unary_c_fft_buffer[index]));
                    auto temp = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
                    if (temp > __dap.spectrum_buffer[index]) {
                        __dap.spectrum_buffer[index] = temp;
                    }
                }
            }
            break;
        case Detection::Average:
            for (auto index = 0; index < temp_point_count; ++index) {
                // __dap.spectrum_buffer[index] += std::log10(std::norm(__dap.temp_unary_c_fft_buffer[index]));
                __dap.spectrum_buffer[index] += std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
            }
            __dap.spectrum_counter++;
            break;
        case Detection::Valley:
            if (__dap.spectrum_counter == 0) {
                for (auto index = 0; index < temp_point_count; ++index) {
                    // __dap.spectrum_buffer[index] = std::log10(std::norm(__dap.temp_unary_c_fft_buffer[index]));
                    __dap.spectrum_buffer[index] = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
                }
                __dap.spectrum_counter = 1;
            } else {
                for (auto index = 0; index < temp_point_count; ++index) {
                    // auto temp = std::log10(std::norm(__dap.temp_unary_c_fft_buffer[index]));
                    auto temp = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
                    if (temp < __dap.spectrum_buffer[index]) {
                        __dap.spectrum_buffer[index] = temp;
                    }
                }
            }
            break;
        case Detection::RMS:
            for (auto index = 0; index < temp_point_count; ++index) {
                // __dap.spectrum_buffer[index] += std::norm(__dap.temp_unary_c_fft_buffer[index]);
                __dap.spectrum_buffer[index] += std::norm(drs->temp_unary_c_fft_buffer[index]);
            }
            __dap.spectrum_counter++;
            break;
        }

        if (drs->ongoing_measuring) {
            return false;
        }

        if (__dcp.measure_detection == Detection::RMS) {
            for (auto index = 0; index < temp_point_count; ++index) {
                __dap.spectrum_buffer[index] = std::log10(__dap.spectrum_buffer[index] / __dap.spectrum_counter);
            }
            __dap.spectrum_counter = 1;
        }

        auto coe = -20 * std::log10(temp_point_count) + drs->window_coe + drs->attenuation + drs->calibrated_level_of_current_frequency + (drs->sampling_data_type == SamplingDataTypeEx::DF_FFT ? -40 : 0);
        for (auto index = 0; index < temp_point_count; ++index) {
            __dap.spectrum_buffer[index] = static_cast<float>(10 * __dap.spectrum_buffer[index] / __dap.spectrum_counter + coe);
        }

        auto spectrum_point_count = static_cast<uint32_t>(1.0 * temp_point_count * drs->bandwidth / drs->sampling_rate + 0.5);
        auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;

        if (__dcp.calibrating_spectrum) {
            // TODO: TBD, not implemented yet
            __dcp.calibrating_spectrum = false;
        }

        {
            MutexLock lock(__measure_buffer_mutex);

            auto raw_data = reinterpret_cast<RawData *>(__dsd.measure_buffer_rear);
            raw_data->tag = static_cast<uint32_t>(MediaType::Spectrum);
            raw_data->version = sizeof(RawSpectrum);
            raw_data->timestamp_seconds = drs->system_timestamp_seconds;
            raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
            raw_data->ddc_count = 0;
            raw_data->ddc_index = 0;
            raw_data->size = sizeof(RawData) + sizeof(RawSpectrum) + sizeof(int16_t) * spectrum_point_count;

            auto spectrum_data = reinterpret_cast<RawSpectrum *>(raw_data->data);
            spectrum_data->frequency = drs->frequency;
            spectrum_data->bandwidth = drs->bandwidth;
            spectrum_data->attenuation = drs->attenuation;
            spectrum_data->data_count = spectrum_point_count;

            for (uint32_t index = 0; index < spectrum_point_count; ++index) {
                spectrum_data->data_collection[index] = static_cast<int16_t>(10 * __dap.spectrum_buffer[(index + spectrum_start_index) % temp_point_count]);
            }

            auto header = reinterpret_cast<RawDataHeader *>(__dsd.measure_buffer_front.get());
            header->data_count++;
            __dsd.measure_buffer_rear += raw_data->size;
        };

        __dap.spectrum_counter = 0;
        std::memset(__dap.spectrum_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT);

        return true;
    }

    bool Driver::process_spectrum_with_r_fft(DriverRealtimeState *drs) {
        return true;
    }

    bool Driver::process_audio(DriverRealtimeState *drs) {
        if (!drs->is_ddc_valid ||
            !__audio_data_stream ||
            (__dcp.operation_media_type & MediaType::Audio) == MediaType::None ||
            drs->sampling_rate_for_ddc < MIN_BASEBAND_SAMPINGRATE_FOR_AUDIO ||
            drs->sampling_rate_for_ddc > MAX_BASEBAND_SAMPINGRATE_FOR_AUDIO ||
            !__dcp.measure_squelch ||
            drs->average_level < __dcp.measure_threshold ||
            __dcp.frequency_mode == FrequencyMode::PScan ||
            __dcp.frequency_mode == FrequencyMode::MPScan ||
            __dcp.frequency_mode == FrequencyMode::DFScan ||
            drs->sampling_data_type != SamplingDataTypeEx::IQ) {
            return false;
        }

        auto buffer = __dap.audio_buffer.get();
        auto &data_count = __dap.valid_audio_data_count;
        auto temp_buffer = reinterpret_cast<std::complex<int16_t> *>(drs->buffer_for_ddc.get());

        std::complex<int16_t> temp_iq(0, 0);
        std::complex<int16_t> iq0(__dap.fm_raw_iq_point);
        std::complex<int16_t> iq1(0, 0);
        auto x = 0.0;

        switch (__dcp.demodulation) {
        case Demodulation::LSB:
        case Demodulation::USB:
        case Demodulation::AM:
            for (uint32_t index = 0; index < drs->points_per_channel; ++index) {
                // std::complex<float> temp_iq(temp_buffer[index].real(), temp_buffer[index].imag());
                temp_iq = temp_buffer[index];
                // buffer[data_count++] = static_cast<int16_t>(std::abs(temp_iq) * 256);
                buffer[data_count++] = static_cast<int16_t>(std::sqrt(temp_iq.real() * temp_iq.real() + temp_iq.imag() * temp_iq.imag()) * 256);
            }
            break;
        case Demodulation::FM:
            for (uint32_t index = 0; index < drs->points_per_channel; ++index) {
                iq1 = temp_buffer[index];
                // x = (iq0.real() * iq1.imag() - iq0.imag() * iq1.real()) / (std::norm(iq1) + 1);
                x = (iq0.real() * iq1.imag() - iq1.real() * iq0.imag()) / ((iq1.real() * iq1.real() + iq1.imag() * iq1.imag()) * 1.0 + 1);
                buffer[data_count++] = static_cast<int16_t>(x * 8192);
                iq0 = iq1;
            }
            __dap.fm_raw_iq_point = iq0;
            break;
        default:
            return false;
        }

        if (__dap.valid_audio_data_count + drs->points_per_channel < MAX_SAMPLING_COUNT) {
            return false;
        }

        // for (uint32_t i = 0; i < data_count; ++i) {
        //     __dap.fir256_buffer[FIXED_FIR_COUNT - 1] = buffer[i];
        //     x = 0.0;
        //     for (auto j = 0; j < FIXED_FIR_COUNT; ++j) {
        //         x += __dap.fir256_buffer[j] * fir256_coefficients[j];
        //     }
        //     std::memcpy(__dap.fir256_buffer.get(), __dap.fir256_buffer.get() + 1, (FIXED_FIR_COUNT - 1) * sizeof(float));
        //     buffer[i] = static_cast<int16_t>(x);
        // }

        // uint32_t index = 0;
        // for (uint32_t i = 0; i < data_count; ++i) {
        //     __dap.fir256_buffer[index] = buffer[i];
        //     x = 0.0;
        //     for (auto j = 0; j < FIXED_FIR_COUNT; ++j) {
        //         // Calculate the correct index considering the circular buffer
        //         uint32_t circular_index = (index + j) % FIXED_FIR_COUNT;
        //         x += __dap.fir256_buffer[circular_index] * fir256_coefficients[j];
        //     }
        //     buffer[i] = static_cast<int16_t>(x);
        //     index = (index + 1) % FIXED_FIR_COUNT; // Move the index in the circular buffer
        // }

        // uint32_t index = 0;
        // for (uint32_t i = 0; i < data_count; ++i) {
        //     float bufferValue = buffer[i];
        //     __dap.fir256_buffer[index] = bufferValue;
        //     float x = 0.0;
        //     uint32_t j = 0, circular_index = index;
        //     for (; j < FIXED_FIR_COUNT - 4; j += 4, circular_index += 4) {
        //         x += __dap.fir256_buffer[circular_index] * fir256_coefficients[j] + __dap.fir256_buffer[circular_index + 1] * fir256_coefficients[j + 1] + __dap.fir256_buffer[circular_index + 2] * fir256_coefficients[j + 2] + __dap.fir256_buffer[circular_index + 3] * fir256_coefficients[j + 3];
        //     }
        //     for (; j < FIXED_FIR_COUNT; ++j, ++circular_index) {
        //         x += __dap.fir256_buffer[circular_index % FIXED_FIR_COUNT] * fir256_coefficients[j];
        //     }
        //     buffer[i] = static_cast<int16_t>(x);
        //     if (++index == FIXED_FIR_COUNT) {
        //         index = 0;
        //     }
        // }

        auto raw_data = reinterpret_cast<RawData *>(__dsd.audio_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::Audio);
        raw_data->version = sizeof(RawAudio);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;
        raw_data->size = sizeof(RawData) + sizeof(RawAudio) + sizeof(int16_t) * data_count;

        auto audio_data = reinterpret_cast<RawAudio *>(raw_data->data);
        audio_data->audio_format = AudioFormat::PCM;
        audio_data->sampling_rate = drs->sampling_rate_for_ddc;
        audio_data->channel_count = 1;
        audio_data->bytes_per_second = static_cast<uint32_t>(drs->sampling_rate_for_ddc * 2);
        audio_data->block_align = 2;
        audio_data->bits_per_sample = 16;
        audio_data->data_count = data_count * sizeof(int16_t);
        std::memcpy(audio_data->data_collection, buffer, audio_data->data_count);

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.audio_buffer_front.get());
        header->data_count++;
        __dsd.audio_buffer_rear += raw_data->size;
        data_count = 0;

        return true;
    }

    bool Driver::process_itu(DriverRealtimeState *drs) {
        // TODO: TBD, not implemented yet
        return false;
    }

    bool Driver::process_fscan(DriverRealtimeState *drs) {
        if (!__scan_data_stream ||
            (__dcp.operation_media_type & MediaType::Scan) == MediaType::None ||
            __dcp.frequency_mode != FrequencyMode::FScan ||
            drs->sampling_data_type != SamplingDataTypeEx::IQ) {
            return false;
        }

        // auto level = get_average_level(reinterpret_cast<int16_t *>(drs->buffer.get()), drs->points_per_channel * 2);
        auto level = drs->average_level;
        switch (__dcp.measure_detection) {
        case Detection::Fast:
            __dap.scan_level_sum = level;
            __dap.scan_level_counter = 1;
            break;
        case Detection::Peak:
            if (level > __dap.scan_level_sum || __dap.scan_level_counter == 0) {
                __dap.scan_level_sum = level;
                __dap.scan_level_counter = 1;
            }
            break;
        case Detection::Average:
            __dap.scan_level_sum += level;
            __dap.scan_level_counter++;
            break;
        case Detection::Valley:
            if (level < __dap.scan_level_sum || __dap.scan_level_counter == 0) {
                __dap.scan_level_sum = level;
                __dap.scan_level_counter = 1;
            }
            break;
        case Detection::RMS:
            __dap.scan_level_sum += level * level;
            __dap.scan_level_counter++;
            break;
        }

        if (drs->ongoing_measuring || drs->ongoing_dwelling) {
            return false;
        }

        if (__dcp.measure_detection == Detection::RMS) {
            __dap.scan_level_sum = std::sqrt(__dap.scan_level_sum / __dap.scan_level_counter);
            __dap.scan_level_counter = 1;
        }

        __dap.scan_buffer[__dap.scan_counter++] = __dap.scan_level_sum / __dap.scan_level_counter + drs->attenuation + drs->calibrated_level_of_current_frequency;

        if (drs->timestamp < __dss.next_scan_timestamp &&
            __dap.scan_counter < MAX_SAMPLING_COUNT &&
            drs->frequency + __dcp.sampling_step < __dcp.stop_frequency) {
            return false;
        }
        if (drs->timestamp >= __dss.next_scan_timestamp) {
            __dss.next_scan_timestamp = drs->timestamp + std::chrono::milliseconds(100);
        }

        auto raw_data = reinterpret_cast<RawData *>(__dsd.scan_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::Scan);
        raw_data->version = sizeof(RawScan);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;
        raw_data->size = sizeof(RawData) + sizeof(RawScan) + sizeof(int16_t) * __dap.scan_counter;

        auto scan_data = reinterpret_cast<RawScan *>(raw_data->data);
        scan_data->segment_index = 0;
        scan_data->start_frequency = __dcp.start_frequency;
        scan_data->stop_frequency = __dcp.stop_frequency;
        scan_data->step_frequency = __dcp.step_frequency;
        scan_data->total_count = static_cast<uint32_t>(1.0 * (__dcp.stop_frequency - __dcp.start_frequency) / __dcp.step_frequency + 1);
        scan_data->offset = drs->scan_point_index - __dap.scan_counter + 1;
        scan_data->data_count = __dap.scan_counter;
        scan_data->signal_count = 0;

        for (uint32_t index = 0; index < scan_data->data_count; ++index) {
            scan_data->data_collection[index] = static_cast<int16_t>(__dap.scan_buffer[index] * 10);
        }

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.scan_buffer_front.get());
        header->data_count++;
        __dsd.scan_buffer_rear += raw_data->size;

        __dap.scan_level_sum = 0;
        __dap.scan_level_counter = 0;
        __dap.scan_counter = 0;
        std::memset(__dap.scan_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT);

        return true;
    }

    bool Driver::process_mscan(DriverRealtimeState *drs) {
        if (!__scan_data_stream ||
            (__dcp.operation_media_type & MediaType::Scan) == MediaType::None ||
            __dcp.frequency_mode != FrequencyMode::MScan ||
            drs->sampling_data_type != SamplingDataTypeEx::IQ) {
            return false;
        }

        // auto level = get_average_level(reinterpret_cast<int16_t *>(drs->buffer.get()), drs->points_per_channel * 2);
        auto level = drs->average_level;
        switch (__dcp.measure_detection) {
        case Detection::Fast:
            __dap.scan_level_sum = level;
            __dap.scan_level_counter = 1;
            break;
        case Detection::Peak:
            if (level > __dap.scan_level_sum || __dap.scan_level_counter == 0) {
                __dap.scan_level_sum = level;
                __dap.scan_level_counter = 1;
            }
            break;
        case Detection::Average:
            __dap.scan_level_sum += level;
            __dap.scan_level_counter++;
            break;
        case Detection::Valley:
            if (level < __dap.scan_level_sum || __dap.scan_level_counter == 0) {
                __dap.scan_level_sum = level;
                __dap.scan_level_counter = 1;
            }
            break;
        case Detection::RMS:
            __dap.scan_level_sum += level * level;
            __dap.scan_level_counter++;
            break;
        }

        if (drs->ongoing_measuring || drs->ongoing_dwelling) {
            return false;
        }

        if (__dcp.measure_detection == Detection::RMS) {
            __dap.scan_level_sum = std::sqrt(__dap.scan_level_sum / __dap.scan_level_counter);
            __dap.scan_level_counter = 1;
        }

        __dap.scan_buffer[__dap.scan_counter++] = __dap.scan_level_sum / __dap.scan_level_counter + drs->attenuation + drs->calibrated_level_of_current_frequency;

        if (drs->timestamp < __dss.next_scan_timestamp &&
            __dap.scan_counter < MAX_SAMPLING_COUNT &&
            (drs->scan_point_index + 1) < __dcp.mscan_count) {
            return false;
        }
        if (drs->timestamp >= __dss.next_scan_timestamp) {
            __dss.next_scan_timestamp = drs->timestamp + std::chrono::milliseconds(100);
        }

        auto raw_data = reinterpret_cast<RawData *>(__dsd.scan_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::Scan | MediaType::Level);
        raw_data->version = sizeof(RawScan);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;
        raw_data->size = sizeof(RawData) + sizeof(RawScan) + sizeof(int16_t) * __dap.scan_counter;

        auto scan_data = reinterpret_cast<RawScan *>(raw_data->data);
        scan_data->segment_index = 0;
        scan_data->start_frequency = 0;
        scan_data->stop_frequency = 0;
        scan_data->step_frequency = 0;
        scan_data->total_count = __dcp.mscan_count;
        scan_data->offset = drs->scan_point_index - __dap.scan_counter + 1;
        scan_data->data_count = __dap.scan_counter;
        scan_data->signal_count = 0;

        for (uint32_t index = 0; index < scan_data->data_count; ++index) {
            scan_data->data_collection[index] = static_cast<int16_t>(__dap.scan_buffer[index] * 10);
        }

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.scan_buffer_front.get());
        header->data_count++;
        __dsd.scan_buffer_rear += raw_data->size;

        __dap.scan_level_sum = 0;
        __dap.scan_level_counter = 0;
        __dap.scan_counter = 0;
        std::memset(__dap.scan_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT);

        return true;
    }

    bool Driver::process_pscan(DriverRealtimeState *drs) {

        if (drs->sampling_data_type == SamplingDataTypeEx::RM_FFT) {
            return process_pscan_with_r_fft(drs);
        }

        if (drs->ongoing_fast_pscan ||
            !__scan_data_stream ||
            !drs->is_fft_valid ||
            ((__dcp.operation_media_type & MediaType::Scan) == MediaType::None) ||
            (__dcp.frequency_mode != FrequencyMode::PScan && __dcp.frequency_mode != FrequencyMode::MPScan)) {
            return false;
        }

        auto n = static_cast<uint32_t>(std::log2(drs->points_per_channel));
        auto temp_point_count = 1 << n;

        switch (__dcp.measure_detection) {
        case Detection::Fast:
            for (auto index = 0; index < temp_point_count; ++index) {
                __dap.spectrum_buffer[index] = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
            }
            __dap.spectrum_counter = 1;
            break;
        case Detection::Peak:
            if (__dap.spectrum_counter == 0) {
                for (auto index = 0; index < temp_point_count; ++index) {
                    __dap.spectrum_buffer[index] = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
                }
                __dap.spectrum_counter = 1;
            } else {
                for (auto index = 0; index < temp_point_count; ++index) {
                    auto temp = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
                    if (temp > __dap.spectrum_buffer[index]) {
                        __dap.spectrum_buffer[index] = temp;
                    }
                }
            }
            break;
        case Detection::Average:
            for (auto index = 0; index < temp_point_count; ++index) {
                __dap.spectrum_buffer[index] += std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
            }
            __dap.spectrum_counter++;
            break;
        case Detection::Valley:
            if (__dap.spectrum_counter == 0) {
                for (auto index = 0; index < temp_point_count; ++index) {
                    __dap.spectrum_buffer[index] = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
                }
                __dap.spectrum_counter = 1;
            } else {
                for (auto index = 0; index < temp_point_count; ++index) {
                    auto temp = std::log10(std::norm(drs->temp_unary_c_fft_buffer[index]));
                    if (temp < __dap.spectrum_buffer[index]) {
                        __dap.spectrum_buffer[index] = temp;
                    }
                }
            }
            break;
        case Detection::RMS:
            for (auto index = 0; index < temp_point_count; ++index) {
                __dap.spectrum_buffer[index] += std::norm(drs->temp_unary_c_fft_buffer[index]);
            }
            __dap.spectrum_counter++;
            break;
        }

        if (drs->ongoing_measuring) {
            return false;
        }

        if (__dcp.measure_detection == Detection::RMS) {
            for (auto index = 0; index < temp_point_count; ++index) {
                __dap.spectrum_buffer[index] = std::log10(__dap.spectrum_buffer[index] / __dap.spectrum_counter);
            }
            __dap.spectrum_counter = 1;
        }

        auto coe = -20 * log10(temp_point_count) + drs->window_coe + drs->attenuation + drs->calibrated_level_of_current_frequency;
        for (auto index = 0; index < temp_point_count; ++index) {
            __dap.spectrum_buffer[index] = 10 * __dap.spectrum_buffer[index] / __dap.spectrum_counter + coe;
        }

        auto spectrum_point_count = static_cast<uint32_t>(1.0 * temp_point_count * drs->bandwidth / drs->sampling_rate + 0.5);
        auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;

        auto rbw = 1.0 * drs->sampling_rate / temp_point_count;
        if (drs->frequency + __dcp.sampling_step / 2 >= __dcp.stop_frequency) {
            if (drs->frequency >= static_cast<int64_t>(__dcp.stop_frequency)) {
                spectrum_point_count = static_cast<uint32_t>(std::fmod(__dcp.stop_frequency - __dcp.start_frequency, __dcp.sampling_step) / rbw + 1);
                spectrum_start_index = temp_point_count - spectrum_point_count + 1;
            } else {
                spectrum_point_count = spectrum_point_count / 2 + static_cast<uint32_t>((__dcp.stop_frequency - drs->frequency) / rbw + 1);
            }
        }

        auto raw_data = reinterpret_cast<RawData *>(__dsd.scan_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::Scan | MediaType::Spectrum);
        raw_data->version = sizeof(RawScan);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;
        raw_data->size = sizeof(RawData) + sizeof(RawScan) + sizeof(int16_t) * spectrum_point_count;

        auto scan_data = reinterpret_cast<RawScan *>(raw_data->data);
        scan_data->segment_index = drs->scan_segment_index;
        scan_data->start_frequency = __dcp.start_frequency;
        scan_data->stop_frequency = __dcp.stop_frequency;
        scan_data->step_frequency = static_cast<uint64_t>(rbw);
        scan_data->total_count = static_cast<uint32_t>((__dcp.stop_frequency - __dcp.start_frequency) / rbw + 1);
        scan_data->offset = static_cast<uint32_t>(drs->scan_point_index * drs->bandwidth / rbw);
        scan_data->data_count = spectrum_point_count;
        scan_data->signal_count = 0;

        for (uint32_t index = 0; index < spectrum_point_count; ++index) {
            scan_data->data_collection[index] = static_cast<int16_t>(10 * __dap.spectrum_buffer[(index + spectrum_start_index) % temp_point_count]);
        }

        auto signals = reinterpret_cast<uint32_t *>(reinterpret_cast<int16_t *>(scan_data->data_collection) + spectrum_point_count);
        if (__dcp.measure_signal) {
            std::list<std::vector<uint32_t>> indexed_signal_list;
            get_indexed_signal_list_from_spectra(indexed_signal_list, drs->frequency - drs->bandwidth / 2, scan_data->data_collection, spectrum_point_count, __dcp.measure_signal_auto_threshold, static_cast<int16_t>(__dcp.measure_signal_threshold * 10), static_cast<int16_t>(-200), static_cast<int16_t>(__dcp.measure_signal_threshold_tolerance * 10), rbw, __dcp.measure_signal_concatenated_bandwidth, __dcp.measure_signal_minimum_bandwidth, __dcp.measure_signal_maximum_bandwidth);
            for (auto indexed_signal_iter = indexed_signal_list.begin(); indexed_signal_iter != indexed_signal_list.end(); indexed_signal_iter++) {
                signals[scan_data->signal_count * 2] = *(indexed_signal_iter->begin());
                signals[scan_data->signal_count * 2 + 1] = *(indexed_signal_iter->end() - 1);
                scan_data->signal_count++;
            }
        }

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.scan_buffer_front.get());
        header->data_count++;
        raw_data->size += sizeof(uint32_t) * scan_data->signal_count * 2;
        __dsd.scan_buffer_rear += raw_data->size;

        __dap.spectrum_counter = 0;
        std::memset(__dap.spectrum_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT);

        return true;
    }

    bool Driver::process_pscan_with_r_fft(DriverRealtimeState *drs) {
        if (drs->ongoing_fast_pscan ||
            !__scan_data_stream ||
            !drs->is_fft_valid ||
            ((__dcp.operation_media_type & MediaType::Scan) == MediaType::None) ||
            (__dcp.frequency_mode != FrequencyMode::PScan && __dcp.frequency_mode != FrequencyMode::MPScan)) {
            return false;
        }

        auto n = static_cast<uint32_t>(std::log2(drs->points_per_channel));
        auto temp_point_count = 1 << n;

        auto coe = drs->window_coe + drs->attenuation + drs->calibrated_level_of_current_frequency + IQ_FFT_SWITCH_LEVEL_CALIB;
        switch (__dcp.measure_detection) {
        case Detection::Fast:
            for (auto index = 0; index < temp_point_count; ++index) {
                // __dap.spectrum_buffer[index] = drs->temp_unary_r_fft_buffer[index];
                __dap.spectrum_buffer[index] = drs->temp_unary_r_fft_buffer[index] + coe;
            }
            __dap.spectrum_counter = 1;
            break;
        case Detection::Peak:
            if (__dap.spectrum_counter == 0) {
                for (auto index = 0; index < temp_point_count; ++index) {
                    // __dap.spectrum_buffer[index] = drs->temp_unary_r_fft_buffer[index];
                    __dap.spectrum_buffer[index] = drs->temp_unary_r_fft_buffer[index] + coe;
                }
                __dap.spectrum_counter = 1;
            } else {
                for (auto index = 0; index < temp_point_count; ++index) {
                    // auto temp = drs->temp_unary_r_fft_buffer[index];
                    auto temp = drs->temp_unary_r_fft_buffer[index] + coe;
                    if (temp > __dap.spectrum_buffer[index]) {
                        __dap.spectrum_buffer[index] = temp;
                    }
                }
            }
            break;
        case Detection::Average:
            for (auto index = 0; index < temp_point_count; ++index) {
                // __dap.spectrum_buffer[index] += drs->temp_unary_r_fft_buffer[index];
                __dap.spectrum_buffer[index] += drs->temp_unary_r_fft_buffer[index] + coe;
            }
            __dap.spectrum_counter++;
            break;
        case Detection::Valley:
            if (__dap.spectrum_counter == 0) {
                for (auto index = 0; index < temp_point_count; ++index) {
                    // __dap.spectrum_buffer[index] = drs->temp_unary_r_fft_buffer[index];
                    __dap.spectrum_buffer[index] = drs->temp_unary_r_fft_buffer[index] + coe;
                }
                __dap.spectrum_counter = 1;
            } else {
                for (auto index = 0; index < temp_point_count; ++index) {
                    // auto temp = drs->temp_unary_r_fft_buffer[index];
                    auto temp = drs->temp_unary_r_fft_buffer[index] + coe;
                    if (temp < __dap.spectrum_buffer[index]) {
                        __dap.spectrum_buffer[index] = temp;
                    }
                }
            }
            break;
        case Detection::RMS:
            for (auto index = 0; index < temp_point_count; ++index) {
                // __dap.spectrum_buffer[index] += drs->temp_unary_r_fft_buffer[index] * drs->temp_unary_r_fft_buffer[index];
                __dap.spectrum_buffer[index] += (drs->temp_unary_r_fft_buffer[index] + coe) * (drs->temp_unary_r_fft_buffer[index] + coe);
            }
            __dap.spectrum_counter++;
            break;
        }

        if (drs->ongoing_measuring) {
            return false;
        }

        if (__dcp.measure_detection == Detection::RMS) {
            for (auto index = 0; index < temp_point_count; ++index) {
                __dap.spectrum_buffer[index] = std::sqrt(__dap.spectrum_buffer[index] / __dap.spectrum_counter);
            }
            __dap.spectrum_counter = 1;
        }

        for (auto index = 0; index < temp_point_count; ++index) {
            // __dap.spectrum_buffer[index] = __dap.spectrum_buffer[index] / __dap.spectrum_counter + coe;
            __dap.spectrum_buffer[index] = __dap.spectrum_buffer[index] / __dap.spectrum_counter;
        }

        auto spectrum_point_count = static_cast<uint32_t>(1.0 * temp_point_count * drs->bandwidth / drs->sampling_rate + 0.5);

#if defined(Z501BX) || defined(Z502AX)
        auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;
#elif defined(Z702BX) || defined(Z702DX)
        auto spectrum_start_index = (temp_point_count - spectrum_point_count) / 2;
#else
        auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;
#endif

        auto rbw = 1.0 * drs->sampling_rate / temp_point_count;
        if (drs->frequency + __dcp.sampling_step / 2 >= __dcp.stop_frequency) {
            if (drs->frequency >= static_cast<int64_t>(__dcp.stop_frequency)) {
#if defined(Z501BX) || defined(Z502AX)
                spectrum_point_count = static_cast<uint32_t>(std::fmod(__dcp.stop_frequency - __dcp.start_frequency, __dcp.sampling_step) / rbw + 1);
                spectrum_start_index = temp_point_count - spectrum_point_count + 1;
#elif defined(Z702BX) || defined(Z702DX)
                spectrum_point_count = static_cast<uint32_t>(std::fmod(__dcp.stop_frequency - __dcp.start_frequency, __dcp.sampling_step) / rbw + 1);
#else
                spectrum_point_count = static_cast<uint32_t>(std::fmod(__dcp.stop_frequency - __dcp.start_frequency, __dcp.sampling_step) / rbw + 1);
                spectrum_start_index = temp_point_count - spectrum_point_count + 1;
#endif
            } else {
                spectrum_point_count = spectrum_point_count / 2 + static_cast<uint32_t>((__dcp.stop_frequency - drs->frequency) / rbw + 1);
            }
        }

        auto raw_data = reinterpret_cast<RawData *>(__dsd.scan_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::Scan | MediaType::Spectrum);
        raw_data->version = sizeof(RawScan);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;
        raw_data->size = sizeof(RawData) + sizeof(RawScan) + sizeof(int16_t) * spectrum_point_count;

        auto scan_data = reinterpret_cast<RawScan *>(raw_data->data);
        scan_data->segment_index = drs->scan_segment_index;
        scan_data->start_frequency = __dcp.start_frequency;
        scan_data->stop_frequency = __dcp.stop_frequency;
        scan_data->step_frequency = static_cast<uint64_t>(rbw);
        scan_data->total_count = static_cast<uint32_t>((__dcp.stop_frequency - __dcp.start_frequency) / rbw + 1);
        scan_data->offset = static_cast<uint32_t>(drs->scan_point_index * drs->bandwidth / rbw);
        scan_data->data_count = spectrum_point_count;
        scan_data->signal_count = 0;

        for (uint32_t index = 0; index < spectrum_point_count; ++index) {
            scan_data->data_collection[index] = static_cast<int16_t>(10 * __dap.spectrum_buffer[(index + spectrum_start_index) % temp_point_count]);
        }

        auto signals = reinterpret_cast<uint32_t *>(reinterpret_cast<int16_t *>(scan_data->data_collection) + spectrum_point_count);
        if (__dcp.measure_signal) {
            std::list<std::vector<uint32_t>> indexed_signal_list;
            get_indexed_signal_list_from_spectra(indexed_signal_list, drs->frequency - drs->bandwidth / 2, scan_data->data_collection, spectrum_point_count, __dcp.measure_signal_auto_threshold, static_cast<int16_t>(__dcp.measure_signal_threshold * 10), static_cast<int16_t>(-200), static_cast<int16_t>(__dcp.measure_signal_threshold_tolerance * 10), rbw, __dcp.measure_signal_concatenated_bandwidth, __dcp.measure_signal_minimum_bandwidth, __dcp.measure_signal_maximum_bandwidth);
            for (auto indexed_signal_iter = indexed_signal_list.begin(); indexed_signal_iter != indexed_signal_list.end(); indexed_signal_iter++) {
                signals[scan_data->signal_count * 2] = *(indexed_signal_iter->begin());
                signals[scan_data->signal_count * 2 + 1] = *(indexed_signal_iter->end() - 1);
                scan_data->signal_count++;
            }
        }

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.scan_buffer_front.get());
        header->data_count++;
        raw_data->size += sizeof(uint32_t) * scan_data->signal_count * 2;
        __dsd.scan_buffer_rear += raw_data->size;

        __dap.spectrum_counter = 0;
        std::memset(__dap.spectrum_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT);

        return true;
    }

    bool Driver::process_fast_pscan(DriverRealtimeState *drs) {
        if (drs->sampling_data_type == SamplingDataTypeEx::RM_FFT) {
            return process_fast_pscan_with_r_fft(drs);
        }
        return false;
    }

    bool Driver::process_fast_pscan_with_r_fft(DriverRealtimeState *drs) {
        if (!drs->ongoing_fast_pscan ||
            !__scan_data_stream ||
            !drs->is_fft_valid ||
            ((__dcp.operation_media_type & MediaType::Scan) == MediaType::None) ||
            (__dcp.frequency_mode != FrequencyMode::PScan)) {
            return false;
        }

        uint32_t scan_point_index = 0;
        uint32_t data_point_index = 0;
        uint32_t bytes_sent = 0;

        auto header = reinterpret_cast<RawDataHeader *>(__dsd.scan_buffer_front.get());
        auto data_count = header->data_count;

        auto n = static_cast<uint32_t>(std::log2(drs->points_per_channel));
        auto temp_point_count = 1 << n;
        auto rbw = 1.0 * drs->sampling_rate / temp_point_count;

        auto raw_data = reinterpret_cast<RawData *>(__dsd.scan_buffer_rear);
        raw_data->tag = static_cast<uint32_t>(MediaType::Scan | MediaType::Spectrum);
        raw_data->version = sizeof(RawScan);
        raw_data->timestamp_seconds = drs->system_timestamp_seconds;
        raw_data->timestamp_nanoseconds = drs->system_timestamp_nanoseconds;
        raw_data->ddc_count = 0;
        raw_data->ddc_index = 0;
        raw_data->size = sizeof(RawData) + sizeof(RawScan);

        auto scan_data = reinterpret_cast<RawScan *>(raw_data->data);
        scan_data->segment_index = 0;
        scan_data->start_frequency = __dcp.start_frequency;
        scan_data->stop_frequency = __dcp.stop_frequency;
        scan_data->step_frequency = static_cast<uint64_t>(rbw);
        scan_data->total_count = static_cast<uint32_t>((__dcp.stop_frequency - __dcp.start_frequency) / rbw + 1);
        scan_data->offset = 0;
        scan_data->data_count = 0;
        scan_data->signal_count = 0;

        raw_data->size += sizeof(uint32_t) * scan_data->signal_count * 2;

        for (uint32_t i = 0; i < drs->total_points; i += drs->points_per_channel) {
            auto temp_unary_r_fft_buffer = drs->temp_unary_r_fft_buffer.get() + i;
            auto frequency = __dcp.start_frequency + __dcp.sampling_step / 2 + i / drs->points_per_channel * __dcp.sampling_step;

            if (frequency > __dcp.stop_frequency) {
                frequency = __dcp.stop_frequency;
            }

            auto coe = drs->window_coe + drs->attenuation + drs->calibrated_level_of_current_frequency + IQ_FFT_SWITCH_LEVEL_CALIB;
            for (auto index = 0; index < temp_point_count; ++index) {
                __dap.spectrum_buffer[index] = temp_unary_r_fft_buffer[index] + coe;
            }

            auto spectrum_point_count = static_cast<uint32_t>(1.0 * temp_point_count * drs->bandwidth / drs->sampling_rate + 0.5);
#if defined(Z501BX) || defined(Z502AX)
            auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;
#elif defined(Z702BX) || defined(Z702DX)
            auto spectrum_start_index = (temp_point_count - spectrum_point_count) / 2;
#else
            auto spectrum_start_index = temp_point_count - spectrum_point_count / 2;
#endif

            if (frequency + __dcp.sampling_step / 2 >= __dcp.stop_frequency) {
                if (frequency >= static_cast<int64_t>(__dcp.stop_frequency)) {
#if defined(Z501BX) || defined(Z502AX)
                    spectrum_point_count = static_cast<uint32_t>(std::fmod(__dcp.stop_frequency - __dcp.start_frequency, __dcp.sampling_step) / rbw + 1);
                    spectrum_start_index = temp_point_count - spectrum_point_count + 1;
#elif defined(Z702BX) || defined(Z702DX)
                    // #elif defined(Z702BX)
                    spectrum_point_count = static_cast<uint32_t>(std::fmod(__dcp.stop_frequency - __dcp.start_frequency, __dcp.sampling_step) / rbw + 1);
#else
                    spectrum_point_count = static_cast<uint32_t>(std::fmod(__dcp.stop_frequency - __dcp.start_frequency, __dcp.sampling_step) / rbw + 1);
                    spectrum_start_index = temp_point_count - spectrum_point_count + 1;
#endif
                } else {
                    spectrum_point_count = spectrum_point_count / 2 + static_cast<uint32_t>((__dcp.stop_frequency - frequency) / rbw + 1);
                }
            }

            if (raw_data->size + sizeof(int16_t) * spectrum_point_count > MAX_SCAN_SIZE) {
                header->data_count = 1;
                __scan_data_stream->write(__dsd.scan_buffer_front.get(), sizeof(RawDataHeader) + raw_data->size, bytes_sent);
                raw_data->size = sizeof(RawData) + sizeof(RawScan) + sizeof(uint32_t) * scan_data->signal_count * 2;
                scan_data->offset = static_cast<uint32_t>(scan_point_index * drs->bandwidth / rbw);
                scan_data->data_count = 0;
                data_point_index = 0;
            }

            scan_data->data_count += spectrum_point_count;
            for (uint32_t index = 0; index < spectrum_point_count; ++index) {
                scan_data->data_collection[data_point_index + index] = static_cast<int16_t>(10 * __dap.spectrum_buffer[(index + spectrum_start_index) % temp_point_count]);
            }
            raw_data->size += sizeof(int16_t) * spectrum_point_count;
            data_point_index += spectrum_point_count;
            scan_point_index++;
            std::memset(__dap.spectrum_buffer.get(), 0, sizeof(float) * MAX_SAMPLING_COUNT);
        }

        header->data_count = data_count;
        header->data_count++;
        __dsd.scan_buffer_rear += raw_data->size;

        return true;
    }

    bool Driver::attach_port(Transmission transmission, std::unique_ptr<StreamExtension> stream) {
        MutexLock cpm_lock(__control_parameter_mutex);
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);

        switch (transmission) {
        case Transmission::IF:
            __if_data_stream = std::move(stream);
            break;
        case Transmission::Audio:
            __audio_data_stream = std::move(stream);
            break;
        case Transmission::Measure:
            __measure_data_stream = std::move(stream);
            break;
        case Transmission::Scan:
            __scan_data_stream = std::move(stream);
            break;
        case Transmission::DDC:
            __ddc_data_stream = std::move(stream);
            break;
        case Transmission::Device:
            __device_data_stream = std::move(stream);
            break;
        default:
            return false;
        }
        return true;
    }

    bool Driver::set_media(MediaType media_data) {
        MutexLock cpm_lock(__control_parameter_mutex);
        // if (__dcp.requested_media_type == media_data) {
        //     return true;
        // }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.requested_media_type = media_data;
        return update_sampling_state();
    }

    bool Driver::get_system_info(std::string &system_info) {
        std::stringstream ss;
        ss << Configurator::get_instance().get_radio_frequency_model() << ",";
        ss << Configurator::get_instance().get_channel_count() << ",";
        ss << std::string(GIT_COMMIT_ID);
        system_info = ss.str();
        return true;
    }

    bool Driver::get_system_version(std::string &system_version) {
        system_version = std::string(GIT_COMMIT_ID);
        return true;
    }

    bool Driver::get_system_radio_info(const RadioControlInformation *&value) {
        return __sdr.get_radio_control_info(value);
    }

    bool Driver::set_frequency(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (value < __radio_control_information->minimum_frequency || value > __radio_control_information->maximum_frequency) {
            return false;
        }
        if (value == __dcp.frequency) {
            return true;
        }

        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.frequency = value;

        if (__dcp.frequency_mode == FrequencyMode::Fixed || __dcp.frequency_mode == FrequencyMode::DDC) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_frequency(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.frequency;
        return true;
    }

    bool Driver::set_frequency_mode(FrequencyMode value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.frequency_mode == value) {
            return true;
        }

        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.frequency_mode = value;
        return update_sampling_state();
    }

    bool Driver::get_frequency_mode(FrequencyMode &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.frequency_mode;
        return true;
    }

    bool Driver::set_span(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.span == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.span = value;
        __dcp.bandwidth = value; // TODO: refactor this to distinguish bandwidth and span
        if (__dcp.frequency_mode == FrequencyMode::Fixed || __dcp.frequency_mode == FrequencyMode::FScan) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_span(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.span;
        return true;
    }

    bool Driver::set_bandwidth(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.bandwidth == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.bandwidth = value;
        __dcp.span = value; // TODO: refactor this to distinguish bandwidth and span
        if (__dcp.frequency_mode == FrequencyMode::Fixed || __dcp.frequency_mode == FrequencyMode::FScan) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_bandwidth(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.bandwidth;
        return true;
    }

    bool Driver::set_radio_frequency_mode(RadioFrequencyMode value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.radio_frequency_mode == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.radio_frequency_mode = value;
        if (!__sdr.set_radio_frequency_mode(value)) {
            return false;
        }
        return update_sampling_state();
    }

    bool Driver::get_radio_frequency_mode(RadioFrequencyMode &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.radio_frequency_mode;
        return true;
    }

    bool Driver::set_agc(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.agc == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.agc = value;
        if (!value) {
            __sdr.set_attenuation(__dcp.attenuation);
        }
        return update_sampling_state();
    }

    bool Driver::get_agc(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.agc;
        return true;
    }

    bool Driver::set_attenuation(int32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (value < __radio_control_information->minimum_attenuation || value > __radio_control_information->maximum_attenuation) {
            return false;
        }
        if (value == __dcp.attenuation) {
            return true;
        }

        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.attenuation = value;
        if (__dcp.agc) {
            return true;
        }
        return update_sampling_state();
    }

    bool Driver::get_attenuation(int32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.attenuation;
        return true;
    }

    bool Driver::set_arc(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.arc == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.arc = value;
        return update_sampling_state();
    }

    bool Driver::get_arc(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.arc;
        return true;
    }

    bool Driver::set_rbw(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.rbw == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.rbw = value;
        return update_sampling_state();
    }

    bool Driver::get_rbw(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.rbw;
        return true;
    }

    bool Driver::get_sbw(uint64_t &value) {
        return __sdr.get_sampling_rate(value);
    }

    bool Driver::set_pscan_bandwidth(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.pscan_bandwidth == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.pscan_bandwidth = value;
        return update_sampling_state();
    }

    bool Driver::get_pscan_bandwidth(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.pscan_bandwidth;
        return true;
    }

    bool Driver::set_pscan_bandwidth_auto(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.auto_pscan_bandwidth == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.auto_pscan_bandwidth = value;
        return update_sampling_state();
    }

    bool Driver::get_pscan_bandwidth_auto(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.auto_pscan_bandwidth;
        return true;
    }

    bool Driver::set_pscan_step_auto(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.auto_pscan_step == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.auto_pscan_step = value;
        return update_sampling_state();
    }

    bool Driver::get_pscan_step_auto(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.auto_pscan_step;
        return true;
    }

    bool Driver::set_pscan_fast(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.fast_pscan == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.fast_pscan = value;
        return update_sampling_state();
    }

    bool Driver::get_pscan_fast(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.fast_pscan;
        return true;
    }

    bool Driver::set_demodulation(Demodulation value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.demodulation == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.demodulation = value;
        return update_sampling_state();
    }

    bool Driver::get_demodulation(Demodulation &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.demodulation;
        return true;
    }

    bool Driver::set_demodulation_bandwidth(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.demodulation_bandwidth == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        if (value > MAX_DEMODULATION_BANDWIDTH) {
            __dcp.demodulation_bandwidth = MAX_DEMODULATION_BANDWIDTH;
        } else {
            __dcp.demodulation_bandwidth = value;
        }
        return update_sampling_state();
    }

    bool Driver::get_demodulation_bandwidth(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        MutexLock msm_lock(__main_sampling_mutex);
        value = __dcp.demodulation_bandwidth;
        return true;
    }

    bool Driver::set_measure_squelch(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_squelch == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_squelch = value;
        return true;
    }

    bool Driver::get_measure_squelch(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_squelch;
        return true;
    }

    bool Driver::set_measure_threshold(int32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_threshold == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_threshold = value < -40 ? -40 : (value > 120 ? 120 : value);
        return true;
    }

    bool Driver::get_measure_threshold(int32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_threshold;
        return true;
    }

    bool Driver::set_measure_dwell_time(uint32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_dwell_time == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_dwell_time = value;
        return true;
    }

    bool Driver::get_measure_dwell_time(uint32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_dwell_time;
        return true;
    }

    bool Driver::set_measure_time(uint32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_time == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_time = value;
        return update_sampling_state();
    }

    bool Driver::get_measure_time(uint32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_time;
        return true;
    }

    bool Driver::set_measure_detection(Detection value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_detection == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_detection = value;
        return update_sampling_state();
    }

    bool Driver::get_measure_detection(Detection &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_detection;
        return true;
    }

    bool Driver::set_measure_bandwidth_xdb(uint32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_bandwidth_xdb == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_bandwidth_xdb = value < 0 ? 0 : (value > 120 ? 120 : value);
        return true;
    }

    bool Driver::get_measure_bandwidth_xdb(uint32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_bandwidth_xdb;
        return true;
    }

    bool Driver::set_measure_bandwidth_beta(uint32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_bandwidth_beta == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_bandwidth_beta = value < 0 ? 0 : (value > 50 ? 50 : value);
        return true;
    }

    bool Driver::get_measure_bandwidth_beta(uint32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_bandwidth_beta == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        value = __dcp.measure_bandwidth_beta;
        return true;
    }

    bool Driver::set_measure_demodulation(Demodulation value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_demodulation == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_demodulation = value;
        return true;
    }

    bool Driver::get_measure_demodulation(Demodulation &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_demodulation;
        return true;
    }

    bool Driver::set_measure_dfind_mode(DFindMode value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_dfind_mode == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_dfind_mode = value;
        return update_sampling_state();
    }

    bool Driver::get_measure_dfind_mode(DFindMode &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_dfind_mode;
        return true;
    }

    bool Driver::set_measure_dfind_average_time(uint32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_dfind_average_time == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_dfind_average_time = value;
        return update_sampling_state();
    }

    bool Driver::get_measure_dfind_average_time(uint32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_dfind_average_time;
        return true;
    }

    bool Driver::set_measure_dfind_level_threshold(int32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_dfind_level_threshold == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_dfind_level_threshold = value < -40 ? -40 : (value > 120 ? 120 : value);
        return update_sampling_state();
    }

    bool Driver::get_measure_dfind_level_threshold(int32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_dfind_level_threshold;
        return true;
    }

    bool Driver::set_measure_dfind_quality_threshold(int32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_dfind_quality_threshold == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_dfind_quality_threshold = value < 0 ? 0 : (value > 100 ? 100 : value);
        return true;
    }

    bool Driver::get_measure_dfind_quality_threshold(int32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_dfind_quality_threshold;
        return true;
    }

    bool Driver::set_measure_dfind_bandwidth(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_dfind_bandwidth == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_dfind_bandwidth = value;
        return update_sampling_state();
    }

    bool Driver::get_measure_dfind_bandwidth(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_dfind_bandwidth;
        return true;
    }

    bool Driver::set_measure_dfind_rbw(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_dfind_rbw == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.measure_dfind_rbw = value;
        return update_sampling_state();
    }

    bool Driver::get_measure_dfind_rbw(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_dfind_rbw;
        return true;
    }

    bool Driver::set_measure_dfind_spectrum_output(uint32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_dfind_spectrum_output_index == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        __dcp.measure_dfind_spectrum_output_index = value;
        return true;
    }

    bool Driver::get_measure_dfind_spectrum_output(uint32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_dfind_spectrum_output_index;
        return true;
    }

    bool Driver::set_measure_signal(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_signal == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        __dcp.measure_signal = value;
        return true;
    }

    bool Driver::get_measure_signal(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_signal;
        return true;
    }

    bool Driver::set_measure_signal_threshold(int32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_signal_threshold == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        __dcp.measure_signal_threshold = value < -40 ? -40 : (value > 120 ? 120 : value);
        return true;
    }

    bool Driver::get_measure_signal_threshold(int32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_signal_threshold;
        return true;
    }

    bool Driver::set_measure_signal_threshold_auto(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_signal_auto_threshold == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        __dcp.measure_signal_auto_threshold = value;
        return true;
    }

    bool Driver::get_measure_signal_threshold_auto(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_signal_auto_threshold;
        return true;
    }

    bool Driver::set_measure_signal_threshold_tolerance(int32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_signal_threshold_tolerance == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        __dcp.measure_signal_threshold_tolerance = value < -40 ? -40 : (value > 120 ? 120 : value);
        return true;
    }

    bool Driver::get_measure_signal_threshold_tolerance(int32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_signal_threshold_tolerance;
        return true;
    }

    bool Driver::set_measure_signal_bandwidth_concatenation(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_signal_concatenated_bandwidth == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        __dcp.measure_signal_concatenated_bandwidth = value;
        return true;
    }

    bool Driver::get_measure_signal_bandwidth_concatenation(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_signal_concatenated_bandwidth;
        return true;
    }

    bool Driver::set_measure_signal_bandwidth_minimum(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_signal_minimum_bandwidth == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        __dcp.measure_signal_minimum_bandwidth = value;
        return true;
    }

    bool Driver::get_measure_signal_bandwidth_minimum(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_signal_minimum_bandwidth;
        return true;
    }

    bool Driver::set_measure_signal_bandwidth_maximum(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.measure_signal_maximum_bandwidth == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        __dcp.measure_signal_maximum_bandwidth = value;
        return true;
    }

    bool Driver::get_measure_signal_bandwidth_maximum(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.measure_signal_maximum_bandwidth;
        return true;
    }

    bool Driver::set_start_frequency(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.start_frequency == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.start_frequency = value;
        if ((__dcp.frequency_mode == FrequencyMode::FScan || __dcp.frequency_mode == FrequencyMode::PScan || __dcp.frequency_mode == FrequencyMode::DFScan) &&
            (__dcp.requested_media_type & (MediaType::Scan | MediaType::DFScan)) != MediaType::None) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_start_frequency(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.start_frequency;
        return true;
    }

    bool Driver::set_stop_frequency(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.stop_frequency == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.stop_frequency = value;
        if ((__dcp.frequency_mode == FrequencyMode::FScan || __dcp.frequency_mode == FrequencyMode::PScan || __dcp.frequency_mode == FrequencyMode::DFScan) &&
            (__dcp.requested_media_type & (MediaType::Scan | MediaType::DFScan)) != MediaType::None) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_stop_frequency(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.stop_frequency;
        return true;
    }

    bool Driver::set_step_frequency(uint64_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.step_frequency == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.step_frequency = value;
        if ((__dcp.frequency_mode == FrequencyMode::FScan ||
             __dcp.frequency_mode == FrequencyMode::PScan ||
             __dcp.frequency_mode == FrequencyMode::DFScan) &&
            (__dcp.requested_media_type & (MediaType::Scan | MediaType::DFScan)) != MediaType::None) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_step_frequency(uint64_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.step_frequency;
        return true;
    }

    bool Driver::set_mscan_count(uint32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.mscan_count == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.mscan_count = value < 0 ? 0 : (value > MAX_MSCAN_COUNT ? MAX_MSCAN_COUNT : value);
        if (__dcp.frequency_mode == FrequencyMode::MScan &&
            (__dcp.requested_media_type & MediaType::Scan) != MediaType::None) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_mscan_count(uint32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.mscan_count;
        return true;
    }

    bool Driver::set_mscan_content(uint32_t index, const MScanControlParameter &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (index < 0 || index >= MAX_MSCAN_COUNT) {
            return false;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.mscan_control_parameter[index] = value;
        if (__dcp.frequency_mode == FrequencyMode::MScan &&
            (__dcp.requested_media_type & MediaType::Scan) != MediaType::None) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_mscan_content(uint32_t index, const MScanControlParameter *&value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (index < 0 || index >= MAX_MSCAN_COUNT) {
            return false;
        }
        value = &__dcp.mscan_control_parameter[index];
        return true;
    }

    bool Driver::set_mpscan_count(uint32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.mpscan_count == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.mpscan_count = value < 0 ? 0 : (value > MAX_MPSCAN_COUNT ? MAX_MPSCAN_COUNT : value);
        if (__dcp.frequency_mode == FrequencyMode::MPScan &&
            (__dcp.requested_media_type & MediaType::Scan) != MediaType::None) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_mpscan_count(uint32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.mpscan_count;
        return true;
    }

    bool Driver::set_mpscan_content(uint32_t index, const ScanControlParameter &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (index < 0 || index >= MAX_MPSCAN_COUNT) {
            return false;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.mpscan_control_parameter[index] = value;
        if (__dcp.frequency_mode == FrequencyMode::MPScan &&
            (__dcp.requested_media_type & MediaType::Scan) != MediaType::None) {
            // When updating sampling state, the first mpscan control parameter will be used to update start/stop/step frequency.
            if (index == 0) {
                __dcp.start_frequency = value.start_frequency;
                __dcp.stop_frequency = value.stop_frequency;
                __dcp.step_frequency = value.step_frequency;
            }
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_mpscan_content(uint32_t index, const ScanControlParameter *&value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (index < 0 || index >= MAX_MPSCAN_COUNT) {
            return false;
        }
        value = &__dcp.mpscan_control_parameter[index];
        return true;
    }

    bool Driver::set_ddc_count(uint32_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.ddc_count == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.ddc_count = value < 0 ? 0 : (value > MAX_DDC_COUNT ? MAX_DDC_COUNT : value);
        if (__dcp.frequency_mode == FrequencyMode::DDC &&
            (__dcp.requested_media_type & MediaType::Spectrum) != MediaType::None) {
            return update_sampling_state();
        }
        return true;
    }

    bool Driver::get_ddc_count(uint32_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.ddc_count;
        return true;
    }

    bool Driver::set_ddc_content(uint32_t index, const DDCControlParameter &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (index < 0 || index >= MAX_DDC_COUNT) {
            return false;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.ddc_control_parameter[index] = value;
        __dap.ddc_fm_raw_iq_point[index] = std::complex<float>(0, 0);
        return update_sampling_state();
    }

    bool Driver::get_ddc_content(uint32_t index, const DDCControlParameter *&value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (index < 0 || index >= MAX_DDC_COUNT) {
            return false;
        }
        value = &__dcp.ddc_control_parameter[index];
        return true;
    }

    bool Driver::add_antenna(const AntennaInfo &antenna_info) {
        MutexLock cpm_lock(__control_parameter_mutex);
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        std::string error_message;
        if (!__antenna_controller.add_antenna(antenna_info, error_message)) {
            std::cerr << RED << error_message << RESET << std::endl;
            return false;
        }
        return update_sampling_state();
    }

    bool Driver::remove_antenna(const std::string &antenna_id) {
        MutexLock cpm_lock(__control_parameter_mutex);
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        std::string error_message;
        std::string temp_antenna_id;
        if (__selected_antenna) {
            __selected_antenna->get_antenna_id(temp_antenna_id);
        }

        if (!__antenna_controller.remove_antenna(antenna_id, error_message)) {
            std::cerr << RED << error_message << RESET << std::endl;
            return false;
        }

        if (temp_antenna_id == antenna_id) {
            __selected_antenna = nullptr;
        }

        return update_sampling_state();
    }

    bool Driver::get_antenna_id(std::vector<std::string> &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        return __antenna_controller.get_antenna_id(value);
    }

    bool Driver::get_antenna_info(const std::string &antenna_id, AntennaInfo *&value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        return __antenna_controller.get_antenna_info(antenna_id, value);
    }

    bool Driver::select_antenna(const std::string &antenna_id) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.selected_antenna_id == antenna_id) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.selected_antenna_id = antenna_id;
        return __dcp.aac ? true : update_sampling_state();
    }

    bool Driver::get_selected_antenna(std::string &antenna_id, std::string &antenna_name) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (!__selected_antenna) {
            return false;
        }
        return __selected_antenna->get_antenna_id(antenna_id) && __selected_antenna->get_antenna_name(antenna_name);
    }

    bool Driver::set_aac(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.aac == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.aac = value;
        return update_sampling_state();
    }

    bool Driver::get_aac(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.aac;
        return true;
    }

    bool Driver::set_polarization(Polarization value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.selected_antenna_polarization == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.selected_antenna_polarization = value;
        return update_sampling_state();
    }

    bool Driver::get_polarization(Polarization &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.selected_antenna_polarization;
        return true;
    }

    bool Driver::set_level_calibration(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.calibrating_level != value) {
            __dcp.calibrating_level = value;
            if (!__dcp.calibrating_level) {
                // TODO: TBD, write data into level calibration file.
            }
        }
        return true;
    }

    bool Driver::get_level_calibration(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.calibrating_level;
        return true;
    }

    bool Driver::set_value_of_level_calibration(int16_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (static_cast<int16_t>(__dcp.calibrated_level * 10) == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.calibrated_level = value / 10.0f;
        return true;
    }

    bool Driver::get_value_of_level_calibration(int16_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = static_cast<int16_t>(__dcp.calibrated_level * 10);
        return true;
    }

    bool Driver::set_spectrum_calibration(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        if (__dcp.calibrating_spectrum != value) {
            __dcp.calibrating_spectrum = value;
            if (!__dcp.calibrating_spectrum) {
                // TODO: TBD, write date into spectrum calibration file.
            }
        }
        return true;
    }

    bool Driver::get_spectrum_calibration(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.calibrating_spectrum;
        return true;
    }

    bool Driver::set_dfind_character_calibration(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        if (__dcp.calibrating_dfind_character != value) {
            __dcp.calibrating_dfind_character = value;
            if (!__dcp.calibrating_dfind_character && __selected_antenna) {
                auto cci = dynamic_cast<CCIExtension *>(__selected_antenna);
                if (cci) {
                    return cci->flush_character();
                }
            }
        }
        return true;
    }

    bool Driver::get_dfind_character_calibration(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.calibrating_dfind_character;
        return true;
    }

    bool Driver::set_angle_of_dfind_calibration(int16_t value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.current_calibrated_angle_of_dfind_character == value) {
            return true;
        }
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        __dcp.current_calibrated_angle_of_dfind_character = value;
        return true;
    }

    bool Driver::get_angle_of_dfind_calibration(int16_t &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.current_calibrated_angle_of_dfind_character;
        return true;
    }

    bool Driver::set_channel_calibrations(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        MutexLock msm_lock(__main_sampling_mutex);
        MutexLock mom_lock(__main_operation_mutex);
        MutexLock dpm_lock(__ddc_processing_mutex);
        auto sse = dynamic_cast<SSExtension *>(this);
        if (sse) {
            if (__dcp.calibrating_channels != value) {
                __dcp.calibrating_channels = value;
                if (!__dcp.calibrating_channels) {
                    return sse->flush_sse_calibration();
                }
            }
            return true;
        } else {
            return false;
        }
    }

    bool Driver::get_channel_calibrations(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.calibrating_channels;
        return true;
    }

    bool Driver::set_device_gps_enable(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.gps_enabled != value) {
            __dcp.gps_enabled = value;
        }
        return true;
    }

    bool Driver::get_device_gps_enable(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.gps_enabled;
        return true;
    }

    bool Driver::set_device_compass_enable(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.compass_enabled != value) {
            __dcp.compass_enabled = value;
        }
        return true;
    }

    bool Driver::get_device_compass_enable(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.compass_enabled;
        return true;
    }

    bool Driver::set_device_power_enable(bool value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        if (__dcp.power_enabled != value) {
            __dcp.power_enabled = value;
        }
        return true;
    }

    bool Driver::get_device_power_enable(bool &value) {
        MutexLock cpm_lock(__control_parameter_mutex);
        value = __dcp.power_enabled;
        return true;
    }
}