/**
 * @file antenna_controller.h
 * @author Chen Peng
 * @brief Factory class providing creation and operation interfaces for both radio monitoring and direction finding antennas.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef ANT_ANTENNA_CONTROLLER_H__
#define ANT_ANTENNA_CONTROLLER_H__

#include "antenna.h"
#include "bll/common_struct.h"
#include "bll/proto_enum.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

using namespace bll;

namespace ant {
    class AntennaController {
      public:
        AntennaController();
        virtual ~AntennaController();

      public:
        AntennaController(const AntennaController &antenna_controller);
        AntennaController(AntennaController &&antenna_controller);
        AntennaController &operator=(const AntennaController &antenna_controller);
        AntennaController &operator=(AntennaController &&antenna_controller);

      public:
        bool add_antenna(const AntennaInfo &antenna_info, std::string &error_info);
        bool remove_antenna(const std::string &antenna_id, std::string &error_info);
        bool get_antenna_id(std::vector<std::string> &value) const;
        bool get_antenna_info(const std::string &antenna_id, AntennaInfo *&value) const;
        bool select_antenna(const std::string &antenna_id, Antenna *&value);
        bool select_antenna(AntennaType antenna_type, Polarization polarization, uint64_t frequency, Antenna *&value);

      public:
        bool load_antenna_configuration();
        bool save_antenna_configuration();

      private:
        std::unique_ptr<Antenna> create_antenna(const AntennaInfo &antenna_info);

      private:
        std::vector<std::unique_ptr<Antenna>> __antennas;
    };
}

#endif