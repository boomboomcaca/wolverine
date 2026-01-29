/**
 * @file tcp_stream.h
 * @author Chen Peng
 * @brief TCP stream class derived from StreamExtension.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CCC_TCP_STREAM_H__
#define CCC_TCP_STREAM_H__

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
    class TcpStream : public StreamExtension {
      public:
        TcpStream(bool server_mode = false);
        virtual ~TcpStream();

        // Server side methods
        bool listen(const std::string &ip_address, uint16_t port);
        bool accept(TcpStream &client);

        // Client side method
        bool connect(const std::string &ip_address, uint16_t port);
        bool is_open() override;
        bool read(uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_read) override;
        bool write(const uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_written) override;

        void close();

        std::string get_local_ip();
        uint16_t get_local_port();

        std::string get_remote_ip();
        uint16_t get_remote_port();

      private:
#ifdef _WIN32
        SOCKET __socket_fd;
#else
        int __socket_fd;
#endif
        bool __server_mode;

        std::string __local_ip;
        uint16_t __local_port;
        std::string __remote_ip;
        uint16_t __remote_port;
    };
}

#endif