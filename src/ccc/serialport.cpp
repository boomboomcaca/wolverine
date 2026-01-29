#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

#include "bll/common_macro.h"
#include "serialport.h"
#include <algorithm>
#include <iostream>

using namespace bll;

namespace ccc {
    SerialPort::SerialPort(const std::string &port_name, int baud_rate, uint32_t timeout) {
#ifdef _WIN32
        int num_chars = MultiByteToWideChar(CP_UTF8, 0, port_name.c_str(), -1, NULL, 0);
        if (num_chars == 0) {
            std::cerr << RED << "Failed to convert port name to wide character string" << RESET << std::endl;
            return;
        }
        std::wstring wide_port_name(num_chars, L'\0');
        if (MultiByteToWideChar(CP_UTF8, 0, port_name.c_str(), -1, &wide_port_name[0], num_chars) == 0) {
            std::cerr << RED << "Failed to convert port name to wide character string" << RESET << std::endl;
            return;
        }

        __handle = CreateFileW(wide_port_name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (__handle == INVALID_HANDLE_VALUE) {
            std::cerr << RED << "Failed to open serial port" << RESET << std::endl;
            return;
        }

        COMSTAT stat = {0};
        DWORD error = 0;
        if (!ClearCommError(__handle, &error, &stat)) {
            CloseHandle(__handle);
            return;
        }

        if (!PurgeComm(__handle, PURGE_TXCLEAR | PURGE_RXCLEAR)) {
            CloseHandle(__handle);
            return;
        }

        DCB dcb_serial_params = {0};
        dcb_serial_params.DCBlength = sizeof(dcb_serial_params);
        if (!GetCommState(__handle, &dcb_serial_params)) {
            std::cerr << RED << "Failed to get serial port parameters" << RESET << std::endl;
            CloseHandle(__handle);
            return;
        }
        dcb_serial_params.BaudRate = baud_rate;
        dcb_serial_params.ByteSize = 8;
        dcb_serial_params.StopBits = ONESTOPBIT;
        dcb_serial_params.Parity = NOPARITY;
        if (!SetCommState(__handle, &dcb_serial_params)) {
            std::cerr << RED << "Failed to set serial port parameters" << RESET << std::endl;
            CloseHandle(__handle);
            return;
        }

        // Set the timeouts after setting the serial port parameters
        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadIntervalTimeout = MAXDWORD;
        timeouts.ReadTotalTimeoutConstant = timeout;
        timeouts.ReadTotalTimeoutMultiplier = MAXDWORD;
        timeouts.WriteTotalTimeoutConstant = timeout;
        timeouts.WriteTotalTimeoutMultiplier = MAXDWORD;
        if (!SetCommTimeouts(__handle, &timeouts)) {
            std::cerr << RED << "Failed to set serial port timeouts" << RESET << std::endl;
            CloseHandle(__handle);
            return;
        }
#else
        __fd = open(port_name.c_str(), O_RDWR | O_NOCTTY | O_SYNC);
        if (__fd < 0) {
            std::cerr << RED << "Failed to open serial port" << RESET << std::endl;
            return;
        }

        termios tty;
        if (tcgetattr(__fd, &tty) != 0) {
            std::cerr << RED << "Failed to get serial port parameters" << RESET << std::endl;
            close(__fd);
            return;
        }
        cfsetospeed(&tty, baud_rate);
        cfsetispeed(&tty, baud_rate);
        tty.c_cflag |= (CLOCAL | CREAD);
        tty.c_cflag &= ~CSIZE;
        tty.c_cflag |= CS8;
        tty.c_cflag &= ~PARENB;
        tty.c_cflag &= ~CSTOPB;
        tty.c_cflag &= ~CRTSCTS;
        tty.c_iflag &= ~ICRNL;
        tty.c_oflag &= ~ONLCR;
        tty.c_iflag &= ~(IXON | IXOFF | IXANY);
        tty.c_oflag &= ~OPOST;
        tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
        tty.c_cc[VTIME] = (timeout / 100 == 0) ? 10 : (timeout / 100);
        tty.c_cc[VMIN] = 0;
        if (tcsetattr(__fd, TCSANOW, &tty) != 0) {
            std::cerr << RED << "Failed to set serial port parameters" << RESET << std::endl;
            close(__fd);
            return;
        }
#endif
    }

    SerialPort::~SerialPort() {
#ifdef _WIN32
        CloseHandle(__handle);
#else
        close(__fd);
#endif
    }

    bool SerialPort::is_open() {
#ifdef _WIN32
        return __handle != INVALID_HANDLE_VALUE;
#else
        return __fd >= 0;
#endif
    }

    bool SerialPort::read(uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_read) {
        bytes_read = 0;
#ifdef _WIN32
        DWORD bytes_to_read = std::min(buffer_size, static_cast<unsigned int>(UINT_MAX));
        DWORD dw_bytes_read = 0;
        if (!ReadFile(__handle, buffer, bytes_to_read, &dw_bytes_read, NULL)) {
            std::cerr << RED << "Failed to read from serial port" << RESET << std::endl;
            return false;
        }
        bytes_read = (uint32_t)dw_bytes_read;
        return true;
#else
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(__fd, &read_fds);

        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 20000;

        auto select_result = select(__fd + 1, &read_fds, NULL, NULL, &timeout);
        if (select_result < 0) {
            std::cerr << RED << "Failed to select serial port" << RESET << std::endl;
            return false;
        } else if (select_result == 0) {
            return false;
        }

        ssize_t result = ::read(__fd, buffer, buffer_size);
        if (result < 0) {
            std::cerr << RED << "Failed to read from serial port" << RESET << std::endl;
            return false;
        }
        bytes_read = static_cast<uint32_t>(result);
        return result != 0;
#endif
    }

    bool SerialPort::write(const uint8_t *buffer, uint32_t buffer_size, uint32_t &bytes_written) {
        bytes_written = 0;
#ifdef _WIN32
        DWORD bytes_to_write = std::min(buffer_size, static_cast<unsigned int>(UINT_MAX));
        DWORD dw_bytes_written = 0;
        if (!WriteFile(__handle, buffer, bytes_to_write, &dw_bytes_written, NULL)) {
            std::cerr << RED << "Failed to write to serial port" << RESET << std::endl;
            return false;
        }
        bytes_written = (uint32_t)dw_bytes_written;
        return true;
#else
        auto result = ::write(__fd, buffer, buffer_size);
        auto wait_result = tcdrain(__fd);
        if (result < 0 || wait_result < 0) {
            if (result < 0) {
                std::cerr << RED << "Failed to write to serial port" << RESET << std::endl;
            }
            if (wait_result < 0) {
                std::cerr << RED << "Failed to wait for serial port" << RESET << std::endl;
            }
            return false;
        }
        bytes_written = static_cast<uint32_t>(result);
        return result != 0;
#endif
    }
}