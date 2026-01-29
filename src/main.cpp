#include "ant/antenna_controller_factory.h"
#include "argparse/argparse.hpp"
#include "bll/common_macro.h"
#include "ccc/stream_factory.h"
#include "cfg/configurator.h"
#include "cmd/scpi_resolver.h"
#include "cmd/scpi_tree.h"
#include "core/driver_factory.h"
#include "core/sdr_factory.h"
#include "test/test.h"
#include <csignal>
#include <iostream>
#include <locale>
#include <memory>
#include <regex>
#include <thread>

using namespace cfg;
using namespace test;
using namespace core;
using namespace ant;
using namespace cmd;
using namespace ccc;

static const std::vector<std::string> radio_frequency_models = {"lxc702bx", "tsrl608a1", "lx26g8n"};

void signal_interupt(int interupt_code) {
    std::cerr << RED << "Application has been interupted with code: " << interupt_code << RESET << std::endl;
    exit(0);
}

void parse_arguments_and_configure(std::string &root_command_name, int argc, char *argv[]) {
    argparse::ArgumentParser parser("wolverine", GIT_COMMIT_ID);

    parser.add_description(R"(Wolverine is a TCP/IP network based radio monitoring and direction finding service.
The arguments below will combine with a specified configuration file and override the corresponding items to generate a in-process configuration.
If you want to generate a configuration file from current configuration, please use the subcommand 'config'.)");

    parser.add_argument("-r", "--root-name")
        .help("set root command name for scpi tree.")
        .action([&root_command_name](const std::string &value) {
            const std::regex re("^[A-Za-z][A-Za-z0-9]*$");
            if (std::regex_match(value, re)) {
                return value;
            } else {
                return std::string{"aleph"};
            }
        })
        .default_value(std::string{"aleph"});
    parser.add_argument("-p", "--control-port")
        .help("set a tcp listening port for this service.")
        .default_value(5025u)
        .scan<'u', uint32_t>();
    parser.add_argument("-m", "--radio-frequency-model")
        .help("set radio frequency model to use.")
        .action([](const std::string &value) {
            if (std::find(radio_frequency_models.begin(), radio_frequency_models.end(), value) != radio_frequency_models.end()) {
                return value;
            }
            return std::string{"tsrl608a1"};
        })
        .default_value(std::string{"tsrl608a1"});
    parser.add_argument("-n", "--channel-count")
        .help("set channel count to use. 1, 2, 3, 5, 7, 9 are supported.")
        .action([](const std::string &value) {
            if (value == "1" || value == "2" || value == "3" || value == "5" || value == "7" || value == "9") {
                return value;
            }
            return std::string{"1"};
        })
        .default_value(std::string{"1"});
    parser.add_argument("-t", "--theoretical-direction-finding")
        .help("set direction finding type to theoretical or experimental.")
        .default_value(false)
        .implicit_value(true);
    parser.add_argument("-s", "--stablization-period")
        .help("set radio frequency stablization period. unit: microseconds(us).")
        .default_value(0u)
        .scan<'u', uint32_t>();
    parser.add_argument("-f", "--frequency-offset-ratio")
        .help("set frequency offset ratio.")
        .default_value(0.0f)
        .scan<'f', float>();
    parser.add_argument("-i", "--invalid-data-percentage")
        .help("set invalid percentage of direction finding data for each sampling channel. unit: %")
        .default_value(0.0f)
        .scan<'f', float>();
    parser.add_argument("-a", "--antenna-info-file")
        .help("set antenna configuration file path.")
        .default_value(std::string{"antenna.json"});
    parser.add_argument("-c", "--config")
        .help("set configuration file path.")
        .default_value(std::string{"config.json"});

    argparse::ArgumentParser sub_parser("config", GIT_COMMIT_ID);
    sub_parser.add_description("Generate file from current configuration.");
    sub_parser.add_argument("-o", "--output")
        .help("set output file path.")
        .default_value(std::string{"config.json"});
    sub_parser.add_argument("-s", "--show")
        .default_value(true)
        .implicit_value(true)
        .help("show the current configuration.");

    parser.add_subparser(sub_parser);

    try {
        parser.parse_args(argc, argv);
    } catch (const std::runtime_error &err) {
        std::cerr << RED << err.what() << RESET << std::endl;
        std::cerr << RED << parser << RESET << std::endl;
        exit(0);
    }

    auto config_file_path = parser.get<std::string>("--config");
    auto &configurator = Configurator::get_instance();
    if (configurator.load(config_file_path)) {
        if (parser.is_used("--control-port")) {
            configurator.set_control_port(parser.get<uint32_t>("--control-port"));
        }
        if (parser.is_used("--radio-frequency-model")) {
            configurator.set_radio_frequency_model(parser.get<std::string>("--radio-frequency-model"));
        }
        if (parser.is_used("--channel-count")) {
            // configurator.set_channel_count(parser.get<uint32_t>("--channel-count"));
            configurator.set_channel_count(static_cast<uint32_t>(std::stoul(parser.get<std::string>("--channel-count"))));
        }
        if (parser.is_used("--theoretical-direction-finding")) {
            configurator.set_theoretical_direction_finding(parser.get<bool>("--theoretical-direction-finding"));
        }
        if (parser.is_used("--stablization-period")) {
            configurator.set_stablization_period(parser.get<uint32_t>("--stablization-period"));
        }
        if (parser.is_used("--frequency-offset-ratio")) {
            configurator.set_frequency_offset_ratio(parser.get<float>("--frequency-offset-ratio"));
        }
        if (parser.is_used("--invalid-data-percentage")) {
            configurator.set_invalid_data_percentage(parser.get<float>("--invalid-data-percentage"));
        }
        if (parser.is_used("--antenna-info-file")) {
            configurator.set_antenna_info_file(parser.get<std::string>("--antenna-info-file"));
        }
    } else {
        configurator.set_control_port(parser.get<uint32_t>("--control-port"));
        configurator.set_radio_frequency_model(parser.get<std::string>("--radio-frequency-model"));
        // configurator.set_channel_count(parser.get<uint32_t>("--channel-count"));
        configurator.set_channel_count(static_cast<uint32_t>(std::stoul(parser.get<std::string>("--channel-count"))));
        configurator.set_theoretical_direction_finding(parser.get<bool>("--theoretical-direction-finding"));
        configurator.set_stablization_period(parser.get<uint32_t>("--stablization-period"));
        configurator.set_frequency_offset_ratio(parser.get<float>("--frequency-offset-ratio"));
        configurator.set_invalid_data_percentage(parser.get<float>("--invalid-data-percentage"));
        configurator.set_antenna_info_file(parser.get<std::string>("--antenna-info-file"));
    }

    if (parser.is_subcommand_used("config")) {
        if (sub_parser.is_used("--output")) {
            std::string config_file_path = sub_parser.get<std::string>("--output");
            configurator.save(config_file_path);
        } else {
            std::cout << configurator.get_config_literals() << std::endl;
        }
        exit(0);
    }
}

void print_configuration() {
    std::cout << "******************WOLVERINE******************" << std::endl;
    std::cout << "Version: " << GIT_COMMIT_ID << std::endl;
    std::cout << "Control port: " << Configurator::get_instance().get_control_port() << std::endl;
    std::cout << "Radio frequency module: " << Configurator::get_instance().get_radio_frequency_model() << std::endl;
    std::cout << "Radio frequency input channels: " << Configurator::get_instance().get_channel_count() << std::endl;
    std::cout << "Theoretical direction finding: " << (Configurator::get_instance().get_theoretical_direction_finding() ? "YES" : "No") << std::endl;
    std::cout << "Antenna configuration file: " << Configurator::get_instance().get_antenna_info_file() << std::endl;
    std::cout << "*********************************************" << std::endl;
}

void listen_and_serve(ScpiTree &scpi_tree) {
    // create tcp server
    auto stream = StreamFactory::create_stream(StreamType::TcpServer, "0.0.0.0", Configurator::get_instance().get_control_port());
    if (!stream) {
        exit(-7);
    }

    // cast to tcp server
    auto server = dynamic_cast<TcpStream *>(stream.get());
    if (!server) {
        exit(-8);
    }

    // accept connection and create a new thread for each connection to resolve scpi command
    while (true) {
        auto client = std::make_unique<TcpStream>();
        while (!server->accept(*client)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            continue;
        }
        std::cout << "Accept an incoming connection: " << client->get_local_ip() << ":" << client->get_local_port() << std::endl;
        std::thread([&scpi_tree, stream_ = std::move(client)]() mutable {
            ScpiResolver resolver(scpi_tree, *stream_);
            std::vector<std::string> commands;
            std::string last_remaining_command = "";
            while (stream_->is_open()) {
                commands.clear();
                std::string temp_last_remaining_command = "";
                if (!resolver.read(commands, temp_last_remaining_command)) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                    continue;
                }
                if (!last_remaining_command.empty() && !commands.empty()) {
                    commands[0] = last_remaining_command + commands[0];
                    last_remaining_command = temp_last_remaining_command;
                }
                for (auto &command : commands) {
                    auto iter = std::find(command.begin(), command.end(), '#');
                    if (iter == command.end()) {
                        std::transform(command.begin(), command.end(), command.begin(), ::tolower);
                    } else {
                        std::transform(command.begin(), iter, command.begin(), ::tolower);
                    }
                    if (resolver.resolve(command)) {
                        continue;
                    }
                    std::cerr << YELLOW << "Failed to resolve: " << command << RESET << std::endl;
                    if (command.find('?') != std::string::npos) {
                        uint32_t buffer_size_written = 0;
                        stream_->write((uint8_t *)"\n", 1, buffer_size_written);
                    }
                }
            }
            std::cout << "Close connection: " << stream_->get_local_ip() << ":" << stream_->get_local_port() << std::endl;
        }).detach();
    }
}

int main(int argc, char *argv[]) {

    // keyboard interrupt handler
    signal(SIGINT, signal_interupt);

    // set locale
    std::setlocale(LC_ALL, "en_US.UTF-8");

    std::string root_command_name = "aleph";
    // parse arguments and configure
    parse_arguments_and_configure(root_command_name, argc, argv);

    // print configuration
    print_configuration();

    // create and initialize sdr for main channel
    std::cout << "Creating sdr..." << std::endl;
    auto sdr = SDRFactory::create_sdr(0, 0);
    if (!sdr) {
        std::cerr << RED << "Failed to create sdr. the RF module does not exist or the specified RF channel count is not supported." << RESET << std::endl;
        return -1;
    }
    if (!sdr->initialize()) {
        std::cerr << RED << "Failed to initialize sdr." << RESET << std::endl;
        return -2;
    }
    std::cout << "Done." << std::endl;

    // create antenna controller for both radio monitoring and direction finding
    std::cout << "Creating antenna controller..." << std::endl;
    auto antenna_controller = AntennaControllerFactory::create_antenna_controller();
    if (!antenna_controller) {
        std::cerr << RED << "Failed to create antenna controller." << RESET << std::endl;
        return -3;
    }
    if (!antenna_controller->load_antenna_configuration()) {
        std::cerr << YELLOW << "No antenna found!!!" << RESET << std::endl;
    }
    std::cout << "Done." << std::endl;

    // create and initialize driver for radio monitoring and direction finding
    std::cout << "Creating radio monitoring and direction finding driver..." << std::endl;
    auto driver = DriverFactory::create_driver(*sdr, *antenna_controller);
    if (!driver) {
        std::cerr << RED << "Failed to create radio monitoring and direction finding driver." << RESET << std::endl;
        return -4;
    }
    if (!driver->initialize()) {
        std::cerr << RED << "Failed to initialize radio monitoring and direction finding driver." << RESET << std::endl;
        return -5;
    }
    std::cout << "Done." << std::endl;

    // create scpi tree binding with driver (whose type is derived from ScpiExtension)
    std::cout << "Creating SCPI command tree..." << std::endl;
    auto scpi_tree = std::make_unique<ScpiTree>(root_command_name, *driver);
    if (!scpi_tree) {
        std::cerr << RED << "Failed to create SCPI command tree." << RESET << std::endl;
        return -6;
    }
    scpi_tree->create();
    std::cout << "Done." << std::endl;
    // listen and serve attached by scpi tree
    /**
     * @brief
     * Firstly, a tcp server will be created and listening on the specified port from global configuration.
     * Secondly,a new thread process will be create for each coming connection tcp stream.
     * And a ScpiResolver which requires a scpi tree (ScpiNode) and the established previously TCP stream will be created to resolve the incoming scpi command.
     * Then each scpi command is resolved, the corresponding scpi node will be called to execute the command using its getter or setter handler.
     * Lastly, Each handler called will call the corresponding driver function (interface of ScpiExtension) to response to the command request.
     */
    std::cout << "Listening and serving..." << std::endl;
    listen_and_serve(*scpi_tree);

    // test::test_main();

    return 0;
}
