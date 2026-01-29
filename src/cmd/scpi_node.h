/**
 * @file scpi_node.h
 * @author Chen Peng
 * @brief SCPI node class.Each node has a keyword, a set handler and a get handler.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CMD_SCPI_NODE_H__
#define CMD_SCPI_NODE_H__

#include "bll/scpi_extension.h"

using namespace bll;

namespace cmd {
    typedef bool (*ScpiSetHandler)(ScpiExtension &scpi, const std::string &parameter);
    typedef bool (*ScpiGetHandler)(ScpiExtension &scpi, const std::string &parameter, std::string &value);

    class ScpiNode {
      public:
        ScpiNode(const std::string &keywords, ScpiExtension &scpi, ScpiSetHandler scpi_set_handler = nullptr, ScpiGetHandler scpi_get_handler = nullptr);
        virtual ~ScpiNode();

      public:
        virtual bool add(ScpiNode *child);
        virtual bool remove(const std::string &keywords);
        virtual bool clear();
        virtual bool find(const std::string &keywords, ScpiNode *&child);
        virtual bool parse(const std::string &command, std::string &value);

      public:
        const std::vector<ScpiNode *> &get_children() const;
        const std::string &get_keywords() const;
        std::string get_short_keywords();

      private:
        const std::string __keywords;
        const uint32_t __short_keyword_length;
        const ScpiSetHandler __scpi_set_handler;
        const ScpiGetHandler __scpi_get_handler;

      protected:
        ScpiExtension &__scpi;
        std::vector<ScpiNode *> __children;
    };
}

#endif