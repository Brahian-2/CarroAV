#pragma once

#include <SDL3/SDL.h>


class Wheel
{

public:

    bool Init(int numero);

    bool Update();

    bool GetIgnition();

    int GetServo();

    int GetThrottle();

    int GetBrake();

    int GetClutch();

    int GetGear();



private:

    SDL_Joystick* joystick = nullptr;


    // Dirección

    int servo = 100;


    // Pedales

    int throttle = 0;

    int brake = 0;

    int clutch = 0;


    // Marchas

    int gear = 0;


    // Encendido motor

    bool ignition = false;

    bool lastR2 = false;

};