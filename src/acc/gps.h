/**
 * @file gps.h
 * @author Chen Peng
 * @brief GPS parser class providing NMEA0183 protocol interfaces available for both GPS and BeiDou.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef AAC_GPS_H__
#define AAC_GPS_H__

#include "bll/proto_struct.h"
#include "misc/mutex_queue.h"
#include <string>

using namespace bll;
using namespace misc;

namespace acc {
    class GPSParser {
      public:
        GPSParser(MutexQueue<std::string> *queue);
        virtual ~GPSParser();

      public:
        bool parse(GPS &gps, uint32_t timeout);

      private:
        MutexQueue<std::string> *__queue;
    };
}

#endif