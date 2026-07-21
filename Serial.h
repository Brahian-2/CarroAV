#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>

#pragma comment(lib, "Ws2_32.lib")

class UdpSender
{
public:

    UdpSender();
    ~UdpSender();

    bool Open(
        const char* ipAddress,
        uint16_t port);

    void Close();

    bool Send(
        uint8_t servo,
        uint8_t throttle,
        uint8_t brake,
        uint8_t clutch,
        uint8_t gear);

private:

    SOCKET udpSocket = INVALID_SOCKET;

    sockaddr_in destination{};

    bool winsockInitialized = false;
};