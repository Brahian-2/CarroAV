#pragma once

#include <cstdint>
#include <string>

#include <WinSock2.h>
#include <WS2tcpip.h>


class UdpSender
{

public:

    UdpSender();

    ~UdpSender();


    bool Open(
        const char* ip,
        uint16_t port);


    bool Send(
        uint8_t servo,
        uint8_t throttle,
        uint8_t brake,
        uint8_t clutch,
        uint8_t gear,
        uint8_t ignition);



    void Close();



private:

    SOCKET socketFD = INVALID_SOCKET;


    sockaddr_in destino{};


    bool inicializado = false;


};