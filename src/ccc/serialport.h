/**
 * @file serialport.h
 * @author Chen Peng
 * @brief Serial port class derived from StreamExtension.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CCC_SERIALPORT_H__
#define CCC_SERIALPORT_H__

#include "bll/stream_extension.h"
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

using namespace bll;

namespace ccc {
    class SerialPort : public StreamExtension {
      public:
        SerialPort(const std::string &port_name, int32_t baud_rate, uint32_t timeout = 2000);
        virtual ~SerialPort();
        bool is_open() override;
        bool read(uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_read) override;
        bool write(const uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_written) override;

      private:
#ifdef _WIN32
        HANDLE __handle;
#else
        int __fd;
#endif
    };
}

#endif