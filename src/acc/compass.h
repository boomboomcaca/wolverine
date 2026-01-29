/**
 * @file compass.h
 * @author Chen Peng
 * @brief Compass parser class providing compass data parsing interfaces for device made by Nanjing Juewei Electronics.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef AAC_COMPASS_H__
#define AAC_COMPASS_H__

#include "bll/proto_struct.h"
#include "misc/mutex_queue.h"
#include <string>

using namespace bll;
using namespace misc;

namespace acc {
    class CompassParser {
      public:
        CompassParser(MutexQueue<std::string> *queue);
        virtual ~CompassParser();

      public:
        bool parse(Compass &compass, uint32_t timeout);

      private:
        MutexQueue<std::string> *__queue;
    };
}

#endif