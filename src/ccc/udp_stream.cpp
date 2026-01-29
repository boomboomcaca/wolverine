#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "bll/common_macro.h"
#include "udp_stream.h"
#include <cstring>
#include <iostream>

using namespace bll;

namespace ccc {
#ifdef _WIN32
    UdpStream::UdpStream(bool server_mode)
        : __socket_fd(INVALID_SOCKET),
          __server_mode(server_mode) {
        WSADATA wsaData;
        int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (result != 0) {
            std::cerr << RED << "Failed to initialize Winsock: " << result << RESET << std::endl;
        }
    }
#else
    UdpStream::UdpStream(bool server_mode)
        : __socket_fd(-1),
          __server_mode(server_mode) {}
#endif

    UdpStream::~UdpStream() {
        close();
#ifdef _WIN32
        WSACleanup();
#endif
    }

    bool UdpStream::is_open() { return __socket_fd != -1; }

    bool UdpStream::bind(const std::string &ip_address, uint16_t port) {
        if (!__server_mode) {
            std::cerr << RED << "Socket work in client mode, can not bind." << RESET << std::endl;
            return false;
        }

        close();

        __socket_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (__socket_fd == -1) {
            std::cerr << RED << "Failed to create socket: " << strerror(errno) << RESET << std::endl;
            return false;
        }

        struct sockaddr_in server_address;
        std::memset(&server_address, 0, sizeof(server_address));
        server_address.sin_family = AF_INET;
        server_address.sin_port = htons(port);
        if (inet_pton(AF_INET, ip_address.c_str(), &server_address.sin_addr) <= 0) {
            std::cerr << RED << "Failed to convert address: " << ip_address << RESET << std::endl;
            return false;
        }

        if (::bind(__socket_fd, (struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
            std::cerr << RED << "Failed to bind socket: " << strerror(errno) << RESET << std::endl;
            return false;
        }

        return true;
    }

    bool UdpStream::connect(const std::string &ip_address, uint16_t port) {
        if (__server_mode) {
            if (!is_open()) {
                std::cerr << RED << "Socket is not open." << RESET << std::endl;
                return false;
            }
        } else {
            close();
            __socket_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
            if (__socket_fd == -1) {
                std::cerr << RED << "Failed to create socket: " << strerror(errno) << RESET << std::endl;
                return false;
            }
        }

        sockaddr_in server_address;
        std::memset(&server_address, 0, sizeof(server_address));
        server_address.sin_family = AF_INET;
        server_address.sin_port = htons(port);
        if (inet_pton(AF_INET, ip_address.c_str(), &server_address.sin_addr) != 1) {
            std::cerr << RED << "Failed to convert address: " << ip_address << RESET << std::endl;
            return false;
        }

        if (::connect(__socket_fd, reinterpret_cast<sockaddr *>(&server_address), sizeof(server_address)) == -1) {
            std::cerr << RED << "Failed to connect to server: " << strerror(errno) << RESET << std::endl;
            return false;
        }

        return true;
    }

    bool UdpStream::read(uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_read) {
        if (!is_open()) {
            std::cerr << RED << "Socket is not connected" << RESET << std::endl;
            return false;
        }

        bytes_read = 0;

        if (!buffer_size) {
            return true;
        }

#ifdef _WIN32
        int result = ::recv(__socket_fd, (char *)buffer, buffer_size, 0);
        if (result == SOCKET_ERROR) {
            int error = WSAGetLastError();
            if (error == WSAEWOULDBLOCK || error == WSAECONNRESET) {
                return false;
            }
            std::cerr << RED << "Failed to receive data from server: " << error << RESET << std::endl;
            return false;
        }
        bytes_read = result;
#else
        ssize_t result = ::recv(__socket_fd, buffer, buffer_size, MSG_DONTWAIT);
        if (result == -1) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                return false;
            }
            std::cerr << RED << "Failed to receive data from server: " << strerror(errno) << RESET << std::endl;
            return false;
        }
        bytes_read = static_cast<uint32_t>(result);
#endif
        return true;
    }

    bool UdpStream::write(const uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_written) {
        if (!is_open()) {
            std::cerr << RED << "Socket is not connected" << RESET << std::endl;
            return false;
        }

        bytes_written = 0;

        if (!buffer_size) {
            return true;
        }

#ifdef _WIN32
        int result = ::send(__socket_fd, (char *)buffer, buffer_size, 0);
        if (result == SOCKET_ERROR) {
            int error = WSAGetLastError();
            if (error == WSAEWOULDBLOCK || error == WSAECONNRESET) {
                return false;
            }
            std::cerr << RED << "Failed to send data to server: " << strerror(errno) << RESET << std::endl;
            return false;
        }
#else
        ssize_t result = ::send(__socket_fd, buffer, buffer_size, MSG_DONTWAIT);
        if (result == -1) {
            std::cerr << RED << "Failed to send data to server: " << strerror(errno) << RESET << std::endl;
            return false;
        }
        bytes_written = static_cast<uint32_t>(result);
#endif

        return true;
    }

    bool UdpStream::close() {
        if (__socket_fd != -1) {
#ifdef _WIN32
            closesocket(__socket_fd);
#else
            ::close(__socket_fd);
#endif
            __socket_fd = -1;
        }
        return true;
    }
}