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
    int GetButton();

private:
    SDL_Joystick* joystick = nullptr;
    int servo = 100;
    int throttle = 0;
    int brake = 0;
    int clutch = 0;
    int gear = 0;

    // BOTON
    int button = -1;
    int lastButton = -1;
    bool ignition = false;
    bool lastR2 = false;
};