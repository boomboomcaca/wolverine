#include "stream_factory.h"

namespace ccc {
    std::unique_ptr<StreamExtension> StreamFactory::create_stream(StreamType stream_type, const std::string &ip_or_name, uint32_t port_or_baudrate) {
        switch (stream_type) {
        case StreamType::TcpClient:
            return create_tcp_client_stream(ip_or_name, port_or_baudrate);
        case StreamType::TcpServer:
            return create_tcp_server_stream(ip_or_name, port_or_baudrate);
        case StreamType::UdpClient:
            return create_udp_client_stream(ip_or_name, port_or_baudrate);
        case StreamType::UdpServer:
            return create_udp_server_stream(ip_or_name, port_or_baudrate);
        case StreamType::SerialPort:
            return create_serialport_stream(ip_or_name, port_or_baudrate);
        default:
            return nullptr;
        }
    }

    std::unique_ptr<TcpStream> StreamFactory::create_tcp_client_stream(const std::string &ip_address, uint16_t port) {
        auto stream = std::make_unique<TcpStream>(false);
        if (!stream->connect(ip_address, port)) {
            return nullptr;
        }
        return stream;
    }

    std::unique_ptr<TcpStream> StreamFactory::create_tcp_server_stream(const std::string &ip_address, uint16_t port) {
        auto stream = std::make_unique<TcpStream>(true);
        if (!stream->listen(ip_address, port)) {
            return nullptr;
        }
        return stream;
    }

    std::unique_ptr<UdpStream> StreamFactory::create_udp_client_stream(const std::string &ip_address, uint16_t port) {
        auto stream = std::make_unique<UdpStream>(false);
        if (!stream->connect(ip_address, port)) {
            return nullptr;
        }
        return stream;
    }

    std::unique_ptr<UdpStream> StreamFactory::create_udp_server_stream(const std::string &ip_address, uint16_t port) {
        auto stream = std::make_unique<UdpStream>(true);
        if (!stream->bind(ip_address, port)) {
            return nullptr;
        }
        return stream;
    }

    std::unique_ptr<SerialPort> StreamFactory::create_serialport_stream(const std::string &port_name, uint32_t baud_rate) {
        return std::make_unique<SerialPort>(port_name, baud_rate);
    }
}