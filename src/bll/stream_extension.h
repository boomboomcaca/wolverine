/**
 * @file stream_extension.h
 * @author Chen Peng
 * @brief Abstract stream class providing read and write interfaces.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef BLL_STREAM_EXTENSION_H__
#define BLL_STREAM_EXTENSION_H__

#include <cstdint>

namespace bll {
    class StreamExtension {
      public:
        StreamExtension();
        virtual ~StreamExtension();

      public:
        virtual bool is_open();
        virtual bool read(uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_read) = 0;
        virtual bool write(const uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_written) = 0;
    };
}

#endif