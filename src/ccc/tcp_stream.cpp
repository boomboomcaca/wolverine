#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#ifdef _MSC_VER
#pragma comment(lib, "ws2_32.lib")
#endif
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "bll/common_macro.h"
#include "tcp_stream.h"
#include <cstring>
#include <iostream>
#include <vector>

using namespace bll;

namespace ccc {
#ifdef _WIN32
    TcpStream::TcpStream(bool server_mode)
        : __socket_fd(INVALID_SOCKET),
          __server_mode(server_mode),
          __local_ip(""),
          __local_port(0),
          __remote_ip(""),
          __remote_port(0) {
        WSADATA wsa_data;
        int result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
        if (result != 0) {
            std::cerr << RED << "Failed to initialize Winsock: " << result << RESET << std::endl;
        }
    }
#else
    TcpStream::TcpStream(bool server_mode)
        : __socket_fd(-1),
          __server_mode(server_mode) {}
#endif

    TcpStream::~TcpStream() {
        close();
#ifdef _WIN32
        WSACleanup();
#endif
    }

    bool TcpStream::is_open() { return __socket_fd != -1; }

    bool TcpStream::listen(const std::string &ip_address, uint16_t port) {
        if (!__server_mode) {
            std::cerr << RED << "Socket work in client mode, can not listen connections." << RESET << std::endl;
            return false;
        }

        __socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (__socket_fd == -1) {
            std::cerr << RED << "Failed to create socket: " << strerror(errno) << RESET << std::endl;
            return false;
        }

        // Set socket to non-blocking mode
#ifdef _WIN32
        DWORD non_blocking_mode = 1;
        if (ioctlsocket(__socket_fd, FIONBIO, &non_blocking_mode) != 0) {
            std::cerr << RED << "Failed to set socket to non-blocking mode: " << WSAGetLastError() << RESET << std::endl;
            return false;
        }
#else
        int flags = fcntl(__socket_fd, F_GETFL, 0);
        if (flags == -1) {
            std::cerr << RED << "Failed to get socket flags: " << strerror(errno) << RESET << std::endl;
            return false;
        }
        if (fcntl(__socket_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
            std::cerr << RED << "Failed to set socket to non-blocking mode: " << strerror(errno) << RESET << std::endl;
            return false;
        }
#endif
        sockaddr_in address;
        std::memset(&address, 0, sizeof(address));
        address.sin_family = AF_INET;
        address.sin_port = htons(port);
        inet_pton(AF_INET, ip_address.c_str(), &address.sin_addr);
        setsockopt(__socket_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&address, sizeof(address));
        if (::bind(__socket_fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == -1) {
            std::cerr << RED << "Failed to bind socket: " << strerror(errno) << RESET << std::endl;
            return false;
        }

        if (::listen(__socket_fd, SOMAXCONN) == -1) {
            std::cerr << RED << "Failed to listen on socket: " << strerror(errno) << RESET << std::endl;
            return false;
        }

        __local_ip = ip_address;
        __local_port = port;

        return true;
    }

    bool TcpStream::accept(TcpStream &client) {

        if (!__server_mode) {
            std::cerr << RED << "Socket work in client mode, can not accept connection." << RESET << std::endl;
            return false;
        }

        if (!is_open()) {
            std::cerr << RED << "Socket is not listening" << RESET << std::endl;
            return false;
        }

        sockaddr_in client_address;
        std::memset(&client_address, 0, sizeof(client_address));
        socklen_t client_address_length = sizeof(client_address);
        auto client_socket = ::accept(__socket_fd, reinterpret_cast<sockaddr *>(&client_address), &client_address_length);
        if (client_socket == -1) {
#ifdef _WIN32
            int error = WSAGetLastError();
            if (error == WSAEWOULDBLOCK || error == WSAECONNRESET) {
                return false;
            }
#else
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                return false;
            }
#endif
            std::cerr << RED << "Failed to accept incoming connection: " << strerror(errno) << RESET << std::endl;
            return false;
        }

        client.__local_ip = __remote_ip = inet_ntoa(client_address.sin_addr);
        client.__local_port = __remote_port = ntohs(client_address.sin_port);

        client.close();
        client.__socket_fd = client_socket;

        return true;
    }

    bool TcpStream::connect(const std::string &ip_address, uint16_t port) {
        if (__server_mode) {
            std::cerr << RED << "Socket work in server mode, can not connect to anther server." << RESET << std::endl;
            return false;
        }

        __socket_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (__socket_fd == -1) {
            std::cerr << RED << "Failed to create socket" << RESET << std::endl;
            return false;
        }

#ifndef _WIN32
        int flags = fcntl(__socket_fd, F_GETFL, 0);
        if (flags == -1) {
            std::cerr << RED << "Failed to get socket flags" << RESET << std::endl;
            close();
            return false;
        }

        if (fcntl(__socket_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
            std::cerr << RED << "Failed to set socket flags" << RESET << std::endl;
            close();
            return false;
        }
#endif

        struct sockaddr_in server_address;
        server_address.sin_family = AF_INET;
        server_address.sin_addr.s_addr = inet_addr(ip_address.c_str());
        server_address.sin_port = htons(port);

        if (::connect(__socket_fd, reinterpret_cast<struct sockaddr *>(&server_address), sizeof(server_address)) == -1) {
#ifdef _WIN32
            int error = WSAGetLastError();
            if (error != WSAEWOULDBLOCK && error != WSAEINPROGRESS) {
                std::cerr << RED << "Failed to connect to server: " << error << RESET << std::endl;
                close();
                return false;
            }
#else
            if (errno != EINPROGRESS) {
                std::cerr << RED << "Failed to connect to server: " << strerror(errno) << RESET << std::endl;
                close();
                return false;
            }
#endif
        }

        __remote_ip = ip_address;
        __remote_port = port;

        struct sockaddr_in local_address;
#ifdef _WIN32
        int local_address_length = sizeof(local_address);
#else
        socklen_t local_address_length = sizeof(local_address);
#endif
        if (::getsockname(__socket_fd, reinterpret_cast<struct sockaddr *>(&local_address), &local_address_length) != -1) {
            __local_ip = inet_ntoa(local_address.sin_addr);
            __local_port = ntohs(local_address.sin_port);
        }

        return true;
    }

    bool TcpStream::read(uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_read) {
        if (__server_mode) {
            std::cerr << RED << "Socket work in server mode, socket can not be read." << RESET << std::endl;
            return false;
        }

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
            std::cerr << RED << "Failed to receive data from socket: " << error << RESET << std::endl;
            return false;
        }
        bytes_read = result;
#else
        ssize_t result = ::recv(__socket_fd, buffer, buffer_size, MSG_DONTWAIT);
        if (result == -1) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                return false;
            }
            std::cerr << RED << "Failed to receive data from socket: " << strerror(errno) << RESET << std::endl;
            return false;
        }
        bytes_read = static_cast<uint32_t>(result);
#endif
        if (!result) {
            close();
            return false;
        }
        return true;
    }

    bool TcpStream::write(const uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_written) {
        if (__server_mode) {
            std::cerr << RED << "Socket work in server mode, socket can not be written." << RESET << std::endl;
            return false;
        }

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
            std::cerr << RED << "Failed to send data to socket: " << error << RESET << std::endl;
            return false;
        }
        bytes_written = result;
#else
        ssize_t result = ::send(__socket_fd, buffer, buffer_size, MSG_DONTWAIT);
        if (result == -1) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                return false;
            }
            std::cerr << RED << "Failed to send data to socket: " << strerror(errno) << RESET << std::endl;
            return false;
        }
        bytes_written = static_cast<uint32_t>(result);
#endif
        if (!result) {
            close();
            return false;
        }
        return true;
    }

    void TcpStream::close() {
        if (is_open()) {
#ifdef _WIN32
            closesocket(__socket_fd);
#else
            ::close(__socket_fd);
#endif
            __socket_fd = -1;
        }
    }

    std::string TcpStream::get_local_ip() {
        return __local_ip;
    }

    uint16_t TcpStream::get_local_port() {
        return __local_port;
    }

    std::string TcpStream::get_remote_ip() {
        return __remote_ip;
    }

    uint16_t TcpStream::get_remote_port() {
        return __remote_port;
    }
}