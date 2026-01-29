/**
 * @file stream_factory.h
 * @author Chen Peng
 * @brief Factory class to create concrete stream objects.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CCC_STREAM_FACTORY_H__
#define CCC_STREAM_FACTORY_H__

#include "bll/common_enum.h"
#include "bll/stream_extension.h"
#include "serialport.h"
#include "tcp_stream.h"
#include "udp_stream.h"
#include <memory>
#include <string>

using namespace bll;

namespace ccc {
    class StreamFactory {
      public:
        StreamFactory() = delete;
        ~StreamFactory() = delete;
        StreamFactory(const StreamFactory &) = delete;
        StreamFactory(StreamFactory &&) = delete;
        StreamFactory &operator=(const StreamFactory &) = delete;
        StreamFactory &operator=(StreamFactory &&) = delete;

      public:
        static std::unique_ptr<StreamExtension> create_stream(StreamType stream_type, const std::string &ip_or_name, uint32_t port_or_baudrate);

      private:
        static std::unique_ptr<TcpStream> create_tcp_client_stream(const std::string &ip_address, uint16_t port);
        static std::unique_ptr<TcpStream> create_tcp_server_stream(const std::string &ip_address, uint16_t port);
        static std::unique_ptr<UdpStream> create_udp_client_stream(const std::string &ip_address, uint16_t port);
        static std::unique_ptr<UdpStream> create_udp_server_stream(const std::string &ip_address, uint16_t port);
        static std::unique_ptr<SerialPort> create_serialport_stream(const std::string &port_name, uint32_t baud_rate);
    };
}

#endif