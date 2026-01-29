/**
 * @file scpi_resolver.h
 * @author Chen Peng
 * @brief SCPI resolver class designed to read and resolve SCPI commands.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CMD_SCPI_RESOLVER_H__
#define CMD_SCPI_RESOLVER_H__

#include "bll/stream_extension.h"
#include "scpi_tree.h"
#include <string>
#include <vector>

using namespace bll;

namespace cmd {
    class ScpiResolver {
      public:
        ScpiResolver(ScpiTree &scpi_tree, StreamExtension &stream, std::string splitter = "\n");
        virtual ~ScpiResolver();

      public:
        bool read(std::vector<std::string> &commands, std::string &last_remaining_command);
        bool resolve(const std::string &command);

      private:
        ScpiTree &__scpi_tree;
        StreamExtension &__stream;
        std::string __splitter;
    };
}

#endif