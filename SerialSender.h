#pragma once
#pragma once

#include <windows.h>
#include <string>

class SerialSender
{

private:
    HANDLE hSerial;

public:
    SerialSender();
    bool Open(
        const std::string& puerto
    );

    void Close();

    void Send(
        int carro,
        int servo,
        int throttle,
        int brake,
        int clutch,
        int gear,
        bool ignition,
        int boton
    );
};