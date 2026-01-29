#include "antenna_controller.h"
#include "cfg/configurator.h"
#include "circular_dfind_antenna.h"
#include "monitoring_antenna.h"
#include <algorithm>
#include <fstream>

using namespace cfg;

namespace ant {
    AntennaController::AntennaController()
        : __antennas() {
    }

    AntennaController::~AntennaController() {
        __antennas.clear();
    }

    AntennaController::AntennaController(const AntennaController &antenna_controller) : __antennas() {
        for (const auto &antenna : antenna_controller.__antennas) {
            AntennaInfo *temp_antenna_info;
            if (antenna->get_antenna_info(temp_antenna_info)) {
                __antennas.push_back(create_antenna(*temp_antenna_info));
            }
        }
    }

    AntennaController::AntennaController(AntennaController &&antenna_controller) : __antennas(std::move(antenna_controller.__antennas)) {
    }

    AntennaController &AntennaController::operator=(const AntennaController &antenna_controller) {
        if (this != &antenna_controller) {
            __antennas.clear();
            for (const auto &antenna : antenna_controller.__antennas) {
                AntennaInfo *temp_antenna_info;
                if (antenna->get_antenna_info(temp_antenna_info)) {
                    __antennas.push_back(create_antenna(*temp_antenna_info));
                }
            }
        }

        return *this;
    }

    AntennaController &AntennaController::operator=(AntennaController &&antenna_controller) {
        if (this != &antenna_controller) {
            __antennas = std::move(antenna_controller.__antennas);
        }

        return *this;
    }

    bool AntennaController::add_antenna(const AntennaInfo &antenna_info, std::string &error_info) {
        auto iter_item = std::find_if(__antennas.begin(), __antennas.end(), [&antenna_info](const std::unique_ptr<Antenna> &antenna) {
            std::string temp_antenna_id;
            if (antenna->get_antenna_id(temp_antenna_id)) {
                return antenna_info.id == temp_antenna_id;
            }
            return false;
        });

        error_info = "";

        if (iter_item != __antennas.end()) {
            error_info = "Antenna with the same id (" + antenna_info.id + ") exists.";
            return false;
        }

        auto antenna = create_antenna(antenna_info);
        if (antenna) {
            error_info = "";
            __antennas.push_back(std::move(antenna));
            if (!save_antenna_configuration()) {
                error_info = "Flush antennas failed";
                return false;
            }
            return true;
        }
        error_info = "Add antenna failed with unknown error.";
        return false;
    }

    bool AntennaController::remove_antenna(const std::string &antenna_id, std::string &error_info) {
        auto iter_item = std::find_if(__antennas.begin(), __antennas.end(), [&antenna_id](const std::unique_ptr<Antenna> &antenna) {
            std::string temp_antenna_id;
            if (antenna->get_antenna_id(temp_antenna_id)) {
                return antenna_id == temp_antenna_id;
            }
            return false;
        });

        error_info = "";

        if (iter_item == __antennas.end()) {
            error_info = "Antenna with specific id not found.";
            return false;
        }
        __antennas.erase(iter_item);

        if (!save_antenna_configuration()) {
            error_info = "Flush antennas failed.";
            return false;
        }
        return true;
    }

    bool AntennaController::get_antenna_id(std::vector<std::string> &value) const {
        value.clear();
        for (const auto &antenna : __antennas) {
            std::string temp_antenna_id;
            if (antenna->get_antenna_id(temp_antenna_id)) {
                value.push_back(temp_antenna_id);
            }
        }
        return true;
    }

    bool AntennaController::get_antenna_info(const std::string &antenna_id, AntennaInfo *&value) const {
        auto iter_item = std::find_if(__antennas.begin(), __antennas.end(), [&antenna_id](const std::unique_ptr<Antenna> &antenna) {
            std::string temp_antenna_id;
            if (antenna->get_antenna_id(temp_antenna_id)) {
                return temp_antenna_id == antenna_id;
            }
            return false;
        });

        if (iter_item != __antennas.end()) {
            return (*iter_item)->get_antenna_info(value);
        }

        return false;
    }

    bool AntennaController::select_antenna(const std::string &antenna_id, Antenna *&value) {
        auto iter_item = std::find_if(__antennas.begin(), __antennas.end(), [&antenna_id](const std::unique_ptr<Antenna> &antenna) {
            std::string temp_antenna_id;
            if (antenna->get_antenna_id(temp_antenna_id)) {
                return temp_antenna_id == antenna_id;
            }
            return false;
        });

        if (iter_item == __antennas.end()) {
            return false;
        }

        value = iter_item->get();
        return true;
    }

    bool AntennaController::select_antenna(AntennaType antenna_type, Polarization polarization, uint64_t frequency, Antenna *&value) {
        auto iter_item = std::find_if(__antennas.begin(), __antennas.end(), [&antenna_type, &polarization, &frequency](const std::unique_ptr<Antenna> &antenna) {
            AntennaType temp_antenna_type;
            Polarization temp_polarization;
            if (antenna->get_antenna_type(temp_antenna_type) && antenna->get_antenna_polarization(temp_polarization) && antenna->frequency_in_range(frequency)) {
                return antenna_type == temp_antenna_type && polarization == temp_polarization;
            }
            return false;
        });

        if (iter_item == __antennas.end()) {
            return false;
        }

        value = iter_item->get();
        return true;
    }

    bool AntennaController::load_antenna_configuration() {
        auto antenna_info_file = Configurator::get_instance().get_antenna_info_file();
        if (antenna_info_file.empty()) {
            return false;
        }

        std::ifstream in_file(antenna_info_file);
        if (!in_file.is_open()) {
            return false;
        }
        nlohmann::json j;
        in_file >> j;
        if (j.is_array()) {
            __antennas.clear();
            for (const auto &item : j) {
                if (!item.contains("antenna_type") || item.at("antenna_type").is_null() || item.at("antenna_type").type() != nlohmann::json::value_t::number_unsigned) {
                    continue;
                }
                AntennaType antenna_type = item.at("antenna_type").get<AntennaType>();
                if (antenna_type == AntennaType::Monitoring) {
                    MonitoringAntennaInfo antenna_info;
                    from_json(item, antenna_info);
                    __antennas.emplace_back(create_antenna(antenna_info));
                } else if (antenna_type == AntennaType::DirectionFinding) {
                    CircularDFindAntennaInfo antenna_info;
                    from_json(item, antenna_info);
                    __antennas.emplace_back(create_antenna(antenna_info));
                }
            }
        }
        in_file.close();

        return true;
    }

    bool AntennaController::save_antenna_configuration() {
        auto antenna_info_file = Configurator::get_instance().get_antenna_info_file();
        if (antenna_info_file.empty()) {
            return false;
        }

        std::ofstream out_file(antenna_info_file);
        if (!out_file.is_open()) {
            return false;
        }
        nlohmann::ordered_json j;
        for (const auto &antenna : __antennas) {
            AntennaInfo *antenna_info = nullptr;
            if (antenna->get_antenna_info(antenna_info) && antenna_info) {
                j.push_back(nlohmann::ordered_json(*antenna_info));
            }
        }
        out_file << j.dump(4);
        out_file.close();

        return true;
    }

    std::unique_ptr<Antenna> AntennaController::create_antenna(const AntennaInfo &antenna_info) {
        if (antenna_info.antenna_type == AntennaType::Monitoring) {
            return std::make_unique<MonitoringAntenna>(antenna_info);
        } else if (antenna_info.antenna_type == AntennaType::DirectionFinding) {
            return std::make_unique<CircularDFindAntenna>(antenna_info);
        }
        return nullptr;
    }
}