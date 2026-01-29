/**
 * @file udp_stream.h
 * @author Chen Peng
 * @brief UDP stream class derived from StreamExtension. Even though UDP technically is not a stream, it is still a good idea to take it as a stream to transmit datagrams.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CCC_UDP_STREAM_H__
#define CCC_UDP_STREAM_H__

#include "bll/stream_extension.h"
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#endif

using namespace bll;

namespace ccc {
    class UdpStream : public StreamExtension {
      public:
        UdpStream(bool server_mode = false);
        virtual ~UdpStream();

        bool bind(const std::string &ip_address, uint16_t port);

        bool connect(const std::string &address, uint16_t port);
        bool is_open() override;
        bool read(uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_read) override;
        bool write(const uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_written) override;

        bool close();

      private:
#ifdef _WIN32
        SOCKET __socket_fd;
#else
        int __socket_fd;
#endif
        bool __server_mode;
    };
}

#endif