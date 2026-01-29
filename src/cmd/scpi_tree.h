/**
 * @file scpi_tree.h
 * @author Chen Peng
 * @brief SCPI tree (root node) class derived from ScpiNode.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CMD_SCPI_TREE_H__
#define CMD_SCPI_TREE_H__

#include "bll/scpi_extension.h"
#include "scpi_node.h"

using namespace bll;

namespace cmd {
    class ScpiTree : public ScpiNode {
      public:
        ScpiTree(const std::string &name, ScpiExtension &scpi);
        virtual ~ScpiTree();

      public:
        void create();
        void destroy();

      public:
        bool add(ScpiNode *child) override;
        bool remove(const std::string &keywords) override;
        bool parse(const std::string &command, std::string &value) override;

      private:
        bool __created;
    };
}

#endif