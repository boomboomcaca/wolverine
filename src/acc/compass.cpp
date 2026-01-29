#include "compass.h"
#include "bll/common_macro.h"
#include <iostream>
#include <sstream>
#include <vector>

using namespace bll;
using namespace misc;

namespace acc {
    static bool validate_checksum(const std::string &value) {
        if (value.size() < 8 || value[0] != '$') {
            return false;
        }

        size_t asterisk_pos = value.find('*');
        if (asterisk_pos == std::string::npos || asterisk_pos + 3 > value.size()) {
            return false;
        }

        uint8_t expected_checksum = 0;
        for (size_t index = 1; index < asterisk_pos; ++index) {
            expected_checksum ^= static_cast<uint8_t>(value[index]);
        }

        uint8_t actual_checksum = 0;
        try {
            actual_checksum = std::stoi(value.substr(asterisk_pos + 1), nullptr, 16);
        } catch (const std::exception &ex) {
            std::cerr << RED << "Error occurs in file: "<< __FILE__ <<", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            return false;
        }

        return expected_checksum == actual_checksum;
    }

    CompassParser::CompassParser(MutexQueue<std::string> *queue)
        : __queue(queue) {}

    CompassParser::~CompassParser() {}

    bool CompassParser::parse(Compass &compass, uint32_t timeout) {
        if (!__queue) {
            return false;
        }

        std::string line;
        if (!__queue->pop(line, timeout)) {
            return false;
        }
        if (!validate_checksum(line)) {
            return false;
        }

        std::string identifier = line.substr(1, 7);
        if (identifier != "PTNTHPR") {
            return false;
        }

        try {
            std::stringstream iss(line);
            std::vector<std::string> fields;
            std::string field;
            while (std::getline(iss, field, ',')) {
                fields.push_back(field);
            }
            if (fields.size() < 7) {
                return false;
            }

            double heading = std::stod(fields[1]);
            double pitch = std::stod(fields[3]);
            double rolling = std::stod(fields[5]);

            compass.heading = static_cast<int32_t>(heading * 10);
            compass.pitch = static_cast<int32_t>(pitch * 10);
            compass.rolling = static_cast<int32_t>(rolling * 10);

            return true;

        } catch (std::exception &ex) {
            std::cerr << RED << "Error occurs in file: "<< __FILE__ <<", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            return false;
        }
    }
}