#include "Serial.h"

Serial::Serial()
{
    hSerial = INVALID_HANDLE_VALUE;
}

Serial::~Serial()
{
    Close();
}

bool Serial::Open(const char* port, int baud)
{
    hSerial = CreateFileA(
        port,
        GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL);

    if (hSerial == INVALID_HANDLE_VALUE)
        return false;

    DCB dcb = { 0 };

    dcb.DCBlength = sizeof(dcb);

    GetCommState(hSerial, &dcb);

    dcb.BaudRate = baud;
    dcb.ByteSize = 8;
    dcb.StopBits = ONESTOPBIT;
    dcb.Parity = NOPARITY;

    SetCommState(hSerial, &dcb);

    COMMTIMEOUTS t = { 0 };

    SetCommTimeouts(hSerial, &t);

    PurgeComm(hSerial,
        PURGE_RXCLEAR |
        PURGE_TXCLEAR);

    return true;
}

void Serial::Close()
{
    if (hSerial != INVALID_HANDLE_VALUE)
    {
        CloseHandle(hSerial);
        hSerial = INVALID_HANDLE_VALUE;
    }
}

bool Serial::Send(
    uint8_t servo,
    uint8_t throttle,
    uint8_t brake,
    uint8_t clutch,
    uint8_t gear)
{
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

    DWORD written;

    return WriteFile(
        hSerial,
        packet,
        sizeof(packet),
        &written,
        NULL);
}