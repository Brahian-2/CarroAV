#include "UdpSender.h"

UdpSender::UdpSender()
{
}

UdpSender::~UdpSender()
{
    Close();
}

bool UdpSender::Open(
    const char* ipAddress,
    uint16_t port)
{
    Close();

    WSADATA wsaData{};

    const int startupResult =
        WSAStartup(
            MAKEWORD(2, 2),
            &wsaData);

    if (startupResult != 0)
        return false;

    winsockInitialized = true;

    udpSocket = socket(
        AF_INET,
        SOCK_DGRAM,
        IPPROTO_UDP);

    if (udpSocket == INVALID_SOCKET)
    {
        Close();
        return false;
    }

    destination = {};

    destination.sin_family = AF_INET;
    destination.sin_port = htons(port);

    const int addressResult =
        InetPtonA(
            AF_INET,
            ipAddress,
            &destination.sin_addr);

    if (addressResult != 1)
    {
        Close();
        return false;
    }

    return true;
}

void UdpSender::Close()
{
    if (udpSocket != INVALID_SOCKET)
    {
        closesocket(udpSocket);
        udpSocket = INVALID_SOCKET;
    }

    if (winsockInitialized)
    {
        WSACleanup();
        winsockInitialized = false;
    }
}

bool UdpSender::Send(
    uint8_t servo,
    uint8_t throttle,
    uint8_t brake,
    uint8_t clutch,
    uint8_t gear)
{
    if (udpSocket == INVALID_SOCKET)
        return false;

    uint8_t packet[7];

    packet[0] = 0xAA;
    packet[1] = servo;
    packet[2] = throttle;
    packet[3] = brake;
    packet[4] = clutch;
    packet[5] = gear;
    packet[6] =
        servo ^
        throttle ^
        brake ^
        clutch ^
        gear;

    const int sentBytes =
        sendto(
            udpSocket,
            reinterpret_cast<const char*>(packet),
            static_cast<int>(sizeof(packet)),
            0,
            reinterpret_cast<const sockaddr*>(&destination),
            sizeof(destination));

    return sentBytes == sizeof(packet);
}