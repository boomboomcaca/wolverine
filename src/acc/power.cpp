#include "power.h"
#include "bll/common_macro.h"
#include <iostream>
#include <sstream>
#include <vector>

using namespace bll;

namespace acc {

    PowerParser::PowerParser(MutexQueue<std::string> *queue)
        : __queue(queue) {}

    PowerParser::~PowerParser() {}

    bool PowerParser::parse(Power &power, uint32_t timeout) {
        if (!__queue) {
            return false;
        }

        std::string line;
        if (!__queue->pop(line, timeout)) {
            return false;
        }
        // (MMM.M NNN.N PPP.P QQQ RR.R S.SS TT.T b7b6b5b4b3b2b1b0<cr>
        // ( is the starting character
        // MMM.M is the battery remaining time in 10-minutes
        // QQQ is the battery percentage left. 0 means 0% and 100 means 100%
        // S.SS is the battery voltage in 10-volts
        // TT.T is the battery temperature in degrees Celsius
        // b7b6b5b4b3b2b1b0 is the battery status, 
        //      we only care about b7 which is 0 if the battery is charging and 1 if the battery is not charging,
        //      and b5 which is 0 if the battery is installed and 1 if the battery is not installed,
        //      and b4 which is 0 if the battery is good and 1 if the battery is bad

        std::stringstream iss(line);
        std::vector<std::string> fields;
        std::string field;
        while (std::getline(iss, field, ' ')) {
            fields.push_back(field);
        }

        if (fields.size() < 8) {
            return false;
        }

        if (fields[0][0] != '(' || fields[7].length() < 8) {
            return false;
        }

        try {
            power.plugged_in = fields[7][0] == '0' ? 1 : 0;
            power.battery_installed = fields[7][2] == '0' ? 1 : 0;
            power.battery_health = fields[7][3] == '0' ? 1 : 0;
            power.battery_percentage = static_cast<int32_t>(std::stod(fields[3]) * 10);
            power.battery_remaining_time = static_cast<int32_t>(std::stod(fields[0].substr(1)) * 10);
            power.battery_voltage = static_cast<int32_t>(std::stod(fields[5]) * 10000);
            power.battery_current = -1;
            power.battery_temperature = static_cast<int32_t>(std::stod(fields[6]) * 10);
            return true;
        } catch (std::exception &ex) {
            std::cerr << RED << "Error occurs in file: " << __FILE__ << ", at line: " << __LINE__ << " with message: " << ex.what() << RESET << std::endl;
            return false;
        }
    }
}