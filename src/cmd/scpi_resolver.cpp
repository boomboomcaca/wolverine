#include "scpi_resolver.h"
#include "misc/utils.h"
#include "scpi_node.h"
#include "scpi_tree.h"

using namespace misc;

namespace cmd {
    ScpiResolver::ScpiResolver(ScpiTree &scpi_tree, StreamExtension &stream, std::string splitter)
        : __scpi_tree(scpi_tree),
          __stream(stream),
          __splitter(splitter) {
    }

    ScpiResolver::~ScpiResolver() {
    }

    bool ScpiResolver::read(std::vector<std::string> &commands, std::string &last_remaining_command) {

        uint8_t buffer[4096] = {0};
        uint32_t bytes_read = 0;
        if (!__stream.read(buffer, sizeof(buffer), bytes_read)) {
            return false;
        }

        std::string command = std::string((char *)buffer);
        split(commands, command, __splitter, true);

        if (commands.size() > 0) {
            last_remaining_command = commands.back();
            commands.pop_back();
        }

        return true;
    }

    bool ScpiResolver::resolve(const std::string &command) {
        if (command.empty()) {
            return false;
        }

        std::cout << "Request -> " << command << std::endl;

        std::string value = "";
        uint32_t written_bytes = 0;

        if (command.find(";") == std::string::npos) {
            if (!__scpi_tree.parse(command, value)) {
                return false;
            }
            if (value.empty()) {
                return true;
            }
            std::cout << GREEN << "Response <- " << value << RESET << std::endl;
            return __stream.write((uint8_t *)(value + '\n').c_str(), static_cast<uint32_t>(value.length() + 1), written_bytes);
        }

        if (command.find(";:") == std::string::npos) {
            auto pos = command.find(":");
            auto keywords = command.substr(0, pos);
            ScpiNode *node = nullptr;
            if (!__scpi_tree.find(keywords, node)) {
                return false;
            }
            std::vector<std::string> commands;
            split(commands, command.substr(pos + 1), ";");
            for (auto cmd : commands) {
                if (!node->parse(cmd, value)) {
                    return false;
                }
                if (value.empty()) {
                    continue;
                }
                std::cout << GREEN << "Response <- " << value << RESET << std::endl;
                __stream.write((uint8_t *)(value + '\n').c_str(), static_cast<uint32_t>(value.length() + 1), written_bytes);
            }
        } else {
            std::vector<std::string> commands;
            split(commands, command, ";:");
            for (auto cmd : commands) {
                if (!__scpi_tree.parse(cmd, value)) {
                    return false;
                }
                if (value.empty()) {
                    continue;
                }
                std::cout << GREEN << "Response <- " << value << RESET << std::endl;
                __stream.write((uint8_t *)(value + '\n').c_str(), static_cast<uint32_t>(value.length() + 1), written_bytes);
            }
        }

        return true;
    }
}