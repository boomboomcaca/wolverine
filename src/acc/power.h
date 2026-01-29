/**
 * @file power.h
 * @author Chen Peng
 * @brief Power parser class providing power data parsing interfaces for TPBM-1210 E/EL
 * @version 0.1
 * @date 2023-12-13
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef AAC_POWER_H__
#define AAC_POWER_H__

#include "bll/proto_struct.h"
#include "misc/mutex_queue.h"
#include <string>

using namespace bll;
using namespace misc;

namespace acc {
    class PowerParser {
      public:
        PowerParser(MutexQueue<std::string> *queue);
        virtual ~PowerParser();

      public:
        bool parse(Power &power, uint32_t timeout);

      private:
        MutexQueue<std::string> *__queue;
    };
}

#endif