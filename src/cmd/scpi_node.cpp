#include "scpi_node.h"
#include "misc/utils.h"
#include <algorithm>

using namespace misc;

#define IS_VOWEL(x) ((x) == 'a' || (x) == 'e' || (x) == 'i' || (x) == 'o' || (x) == 'u' || (x) == 'A' || (x) == 'E' || (x) == 'I' || (x) == 'O' || (x) == 'U')

namespace cmd {
    ScpiNode::ScpiNode(const std::string &keywords, ScpiExtension &scpi, ScpiSetHandler scpi_set_handler, ScpiGetHandler scpi_get_handler)
        : __keywords(keywords),
          __short_keyword_length(keywords.length() < 4 ? static_cast<uint32_t>(keywords.length()) : (IS_VOWEL(keywords[3]) ? 3 : 4)),
          __scpi_set_handler(scpi_set_handler),
          __scpi_get_handler(scpi_get_handler),
          __scpi(scpi),
          __children() {
    }

    ScpiNode::~ScpiNode() {
        __children.clear();
    }

    bool ScpiNode::add(ScpiNode *child) {
        ScpiNode *node = nullptr;
        if (!find(child->__keywords, node)) {
            __children.push_back(child);
            return true;
        }

        return false;
    }

    bool ScpiNode::remove(const std::string &keywords) {
        auto iter_item = std::find_if(__children.begin(), __children.end(), [&keywords](ScpiNode *node) {
            std::string temp_keywords = keywords;
            std::string node_keywords = temp_keywords.length() == node->__short_keyword_length ? node->__keywords.substr(0, node->__short_keyword_length) : node->__keywords;
            return temp_keywords == node_keywords;
        });

        if (iter_item != __children.end()) {
            __children.erase(iter_item);
            return true;
        }

        return false;
    }

    bool ScpiNode::clear() {
        __children.clear();
        return true;
    }

    bool ScpiNode::find(const std::string &keywords, ScpiNode *&child) {
        auto iter_item = std::find_if(__children.begin(), __children.end(), [&keywords](ScpiNode *node) {
            std::string temp_keywords = keywords;
            std::string node_keywords = temp_keywords.length() == node->__short_keyword_length ? node->__keywords.substr(0, node->__short_keyword_length) : node->__keywords;
            return temp_keywords == node_keywords;
        });

        if (iter_item != __children.end()) {
            child = *iter_item;
            return true;
        } else {
            child = nullptr;
            return false;
        }
    }

    bool ScpiNode::parse(const std::string &command, std::string &value) {
        if (!command.empty() && ::isalpha(command[0])) {
            std::string key;
            std::size_t index = 0;
            for (auto ch : command) {
                if (::isalpha(ch)) {
                    key += ch;
                    ++index;
                } else {
                    break;
                }
            }

            ScpiNode *node = nullptr;
            if (!find(key, node)) {
                return false;
            } else {
                std::string sub_command = "";
                if (index < command.length()) {
                    if (':' == command[index]) {
                        index += 1;
                    }
                    sub_command = command.substr(index);
                }
                return node->parse(sub_command, value);
            }
        } else {
            auto parameter = command;
            trim_whitespace(parameter);

            auto index = parameter.find("?");
            if (index != std::string::npos) {
                return __scpi_get_handler ? __scpi_get_handler(__scpi, parameter, value) : false;
            } else {
                value = "";
                return __scpi_set_handler ? __scpi_set_handler(__scpi, parameter) : false;
            }
        }
    }

    const std::vector<ScpiNode *> &ScpiNode::get_children() const {
        return __children;
    }

    const std::string &ScpiNode::get_keywords() const {
        return __keywords;
    }

    std::string ScpiNode::get_short_keywords() {
        return __keywords.substr(0, __short_keyword_length);
    }
}