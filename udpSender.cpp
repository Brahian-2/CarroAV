#include "UdpSender.h"

#include <iostream>



const uint8_t HEADER = 0xAA;



UdpSender::UdpSender()
{

}



UdpSender::~UdpSender()
{
    Close();
}





bool UdpSender::Open(
    const char* ip,
    uint16_t port)
{


    WSADATA wsa;


    if (
        WSAStartup(
            MAKEWORD(2, 2),
            &wsa)
        != 0)
    {

        return false;

    }




    socketFD =
        socket(
            AF_INET,
            SOCK_DGRAM,
            IPPROTO_UDP);



    if (socketFD == INVALID_SOCKET)
    {

        return false;

    }





    destino.sin_family =
        AF_INET;



    destino.sin_port =
        htons(port);



    inet_pton(
        AF_INET,
        ip,
        &destino.sin_addr);




    inicializado = true;



    return true;

}







bool UdpSender::Send(
    uint8_t servo,
    uint8_t throttle,
    uint8_t brake,
    uint8_t clutch,
    uint8_t gear,
    uint8_t ignition)
{


    if (!inicializado)
        return false;




    uint8_t paquete[8];



    paquete[0] = HEADER;


    paquete[1] = servo;


    paquete[2] = throttle;


    paquete[3] = brake;


    paquete[4] = clutch;


    paquete[5] = gear;


    paquete[6] = ignition;




    // checksum

    paquete[7] =
        paquete[1] ^
        paquete[2] ^
        paquete[3] ^
        paquete[4] ^
        paquete[5] ^
        paquete[6];






    int resultado =
        sendto(
            socketFD,
            (const char*)paquete,
            8,
            0,
            (sockaddr*)&destino,
            sizeof(destino));



    return resultado == 8;

}







void UdpSender::Close()
{

    if (socketFD != INVALID_SOCKET)
    {

        closesocket(
            socketFD);


        socketFD =
            INVALID_SOCKET;

    }



    if (inicializado)
    {

        WSACleanup();

        inicializado = false;

    }

}