#include "SerialSender.h"
#include <iostream>

SerialSender::SerialSender()
{
    hSerial = INVALID_HANDLE_VALUE;
}

//-------------------------------------------------
// ABRIR COM
//-------------------------------------------------

bool SerialSender::Open(const std::string& puerto)
{
    std::wstring wPuerto =
        L"\\\\.\\" +
        std::wstring(puerto.begin(), puerto.end());
    hSerial = CreateFile(
        wPuerto.c_str(),
        GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (hSerial ==INVALID_HANDLE_VALUE)
    {
        std::cout
            <<
            "Error abriendo "
            <<
            puerto
            <<
            std::endl;
        return false;
    }

    DCB dcb = { 0 };
    dcb.DCBlength = sizeof(dcb);

    GetCommState(hSerial, &dcb);
    dcb.BaudRate = CBR_115200;

    dcb.ByteSize =8;

    dcb.StopBits = ONESTOPBIT;

    dcb.Parity = NOPARITY;

    SetCommState(hSerial,&dcb);

    std::cout
        <<
        "Serial conectado "
        <<
        puerto
        <<
        std::endl;
    return true;
}

//-------------------------------------------------
// CERRAR
//-------------------------------------------------

void SerialSender::Close()
{
    if (hSerial != INVALID_HANDLE_VALUE)
    {
        CloseHandle(hSerial);
    }
}

//-------------------------------------------------
// ENVIAR DATOS
//-------------------------------------------------

void SerialSender::Send(
    int carro,
    int servo,
    int throttle,
    int brake,
    int clutch,
    int gear,
    bool ignition,
    int boton
)
{
    if (hSerial ==INVALID_HANDLE_VALUE)
        return;

    std::string mensaje;
    if (carro == 1)
    {
        mensaje = "CARRO1;";
    }

    else
    {
        mensaje = "CARRO2;";
    }

    mensaje +=
        "STEER:" +
        std::to_string(servo)

        +
        ";THROTTLE:" +
        std::to_string(throttle)

        +
        ";BRAKE:" +
        std::to_string(brake)

        +
        ";CLUTCH:" +
        std::to_string(clutch)

        +
        ";GEAR:" +
        std::to_string(gear)

        +
        ";BUTTON:" +
        std::to_string(boton)

        +
        ";IGNITION:" +
        std::to_string(ignition)

        +
        "\n";

    DWORD enviados;
    WriteFile(
        hSerial,
        mensaje.c_str(),
        mensaje.length(),
        &enviados,
        NULL
    );
}