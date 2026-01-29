#include "gps.h"
#include "bll/common_macro.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

using namespace bll;
using namespace misc;

namespace acc {
    static int64_t get_unix_timestamp(const std::string &date_str, const std::string &time_str) {
        if (date_str.size() < 6 || time_str.size() < 10) {
            return 0;
        }

        int day = std::stoi(date_str.substr(0, 2));
        int month = std::stoi(date_str.substr(2, 2));
        int year = std::stoi(date_str.substr(4, 2));

        int hours = std::stoi(time_str.substr(0, 2));
        int minutes = std::stoi(time_str.substr(2, 2));
        double seconds = std::stod(time_str.substr(4));

        struct tm time_info = {0};
        time_info.tm_year = year + 100;
        time_info.tm_mon = month - 1;
        time_info.tm_mday = day;
        time_info.tm_hour = hours;
        time_info.tm_min = minutes;
        time_info.tm_sec = static_cast<int>(seconds);
        double fractional_seconds = seconds - time_info.tm_sec;

        std::chrono::duration<double> fractional_duration{fractional_seconds};

        static time_t time_zone_offset_in_seconds = -1;
        if (time_zone_offset_in_seconds == -1) {
            auto now = std::chrono::system_clock::now();
            auto now_time_t = std::chrono::system_clock::to_time_t(now);
            time_zone_offset_in_seconds = now_time_t - std::mktime(std::gmtime(&now_time_t));
        }

        auto timestamp = std::chrono::system_clock::from_time_t(std::mktime(&time_info) + time_zone_offset_in_seconds) + fractional_duration;
        auto unix_timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(timestamp.time_since_epoch()).count();
        return unix_timestamp;
    }

    static bool validate_checksum(const std::string &value) {
        if (value.size() < 4 || value[0] != '$') {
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
            std::cerr << RED << "Error occurs in file: " << __FILE__ << ", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            return false;
        }

        return expected_checksum == actual_checksum;
    }

    static bool parse_rmc(GPS &gps, const std::string &value) {
        try {
            std::istringstream iss(value);
            /**
             * 0 - prefix, the value is "$GPRMC" for GPS or "BDRMC" for Beidou
             * 1 - UTC time
             * 2 - Status
             * 3 - Latitude
             * 4 - Latitude direction, N for the North, S for the South
             * 5 - Longitude
             * 6 - Longitdue direction, E for the East, W for the West
             * 7 - Speed
             * 8 - Heading
             * 9 - Date
             * 10 - Magnetic variation
             * 11 - Magnetic variation direction, E for the East, W for the West
             * 12 - Mode and checkcum, sperated by "*", the previos part ahead "*" is the mode whose value is among A, D, and E
             */
            std::vector<std::string> fields;
            std::string field;
            while (std::getline(iss, field, ',')) {
                fields.push_back(field);
            }
            if (fields.size() < 12 || fields[0].substr(3) != "RMC" || fields[2].empty() || fields[2][0] != 'A') {
                gps.status = 0;
                return false;
            }

            int64_t timestamp = get_unix_timestamp(fields[9], fields[1]);
            double latitude = std::stod(fields[3].substr(0, 2)) + std::stod(fields[3].substr(2)) / 60.0;
            if (fields[4] == "S") {
                latitude = -latitude;
            }
            double longitude = std::stod(fields[5].substr(0, 3)) + std::stod(fields[5].substr(3)) / 60.0;
            if (fields[6] == "W") {
                longitude = -longitude;
            }
            double speed = std::stod(fields[7]) * 0.514444;
            double heading = fields[8].size() > 0 ? std::stod(fields[8]) : 0.0;

            gps.timestamp_seconds = static_cast<uint32_t>(timestamp / 1000000000);
            gps.timestamp_nanoseconds = static_cast<uint32_t>(timestamp % 1000000000);
            gps.latitude = static_cast<int32_t>(latitude * 1e6);
            gps.longitude = static_cast<int32_t>(longitude * 1e6);
            gps.speed = static_cast<int32_t>(speed * 1000);
            gps.heading = static_cast<int32_t>(heading * 100);
            gps.status = 1;

            return true;
        } catch (const std::exception &ex) {
            std::cerr << RED << "Error occurs in file: " << __FILE__ << ", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            return false;
        }
    }

    static bool parse_gga(GPS &gps, const std::string &value) {
        try {
            std::istringstream iss(value);
            /**
             * 0 - Prefix
             * 1 - UTC time
             * 2 - Latitude
             * 3 - Latitude direction, N for the North, S for the South
             * 4 - Longitude
             * 5 - Longitdue direction, E for the East, W for the West
             * 6 - Quality indicator
             * 7 - Number of satellites
             * 8 - Horizontial dilution of precision
             * 9 - Altitude avove mean sea level
             * 10 - Altitude unit
             * 11 - Geo idal separation
             * 12 - Geoidal separation unit
             * 13 - Age of differential GPS data
             * 14 - Differential reference station ID
             */
            std::vector<std::string> fields;
            std::string field;
            while (std::getline(iss, field, ',')) {
                fields.push_back(field);
            }
            if (fields.size() < 14 || fields[0].substr(3) != "GGA" || fields[6] == "0") {
                gps.status = 0;
                return false;
            }

            double latitude = std::stod(fields[2].substr(0, 2)) + std::stod(fields[2].substr(2)) / 60.0;
            if (fields[3] == "S") {
                latitude = -latitude;
            }
            double longitude = std::stod(fields[4].substr(0, 3)) + std::stod(fields[4].substr(3)) / 60.0;
            if (fields[5] == "W") {
                longitude = -longitude;
            }
            double altitude = std::stod(fields[9]);
            int satellites = std::stoi(fields[7]);

            gps.latitude = static_cast<int32_t>(latitude * 1e6);
            gps.longitude = static_cast<int32_t>(longitude * 1e6);
            gps.altitude = static_cast<int32_t>(altitude * 10);
            gps.satellites = static_cast<uint16_t>(satellites);
            gps.status = 1;

            return true;
        } catch (const std::exception &ex) {
            std::cerr << RED << "Error occurs in file: " << __FILE__ << ", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            return false;
        }
    }

    static bool parse_gll(GPS &gps, const std::string &value) {
        try {
            std::istringstream iss(value);
            /**
             * 0 - Prefix
             * 1 - Latitude (ddmm.mmmmm format)
             * 2 - Latitude direction (N = north, S = south)
             * 3 - Longitude (dddmm.mmmmm format)
             * 4 - Longitude direction (E = east, W = west)
             * 5 - UTC time (hhmmss.ss format)
             * 6 - Status (A = data valid, V = data invalid)
             * 7 - Mode indicator (A = autonomous mode, D = differential mode, E = estimated mode, N = not valid, S = simulator mode)
             */
            std::vector<std::string> fields;
            std::string field;
            while (std::getline(iss, field, ',')) {
                fields.push_back(field);
            }
            if (fields.size() < 7 || fields[0].substr(3) != "GLL" || fields[6] != "A") {
                gps.status = 0;
                return false;
            }

            double latitude = std::stod(fields[1].substr(0, 2)) + std::stod(fields[1].substr(2)) / 60;
            if (fields[2] == "S") {
                latitude = -latitude;
            }
            double longitude = std::stod(fields[3].substr(0, 3)) + std::stod(fields[3].substr(3)) / 60;
            if (fields[4] == "W") {
                longitude = -longitude;
            }

            gps.latitude = static_cast<int32_t>(latitude * 1e6);
            gps.longitude = static_cast<int32_t>(longitude * 1e6);
            gps.status = 1;

            return true;
        } catch (const std::exception &ex) {
            std::cerr << RED << "Error occurs in file: " << __FILE__ << ", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            return false;
        }
    }

    GPSParser::GPSParser(MutexQueue<std::string> *queue)
        : __queue(queue) {}

    GPSParser::~GPSParser() {}

    bool GPSParser::parse(GPS &value, uint32_t timeout) {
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

        std::string type = line.substr(3, 3);
        if (type == "RMC") {
            return parse_rmc(value, line);
        } else if (type == "GGA") {
            return parse_gga(value, line);
        } else if (type == "GLL") {
            return parse_gll(value, line);
        }
        return false;
    }
}
