#include "Wheel.h"

#include <iostream>


bool Wheel::Init()
{
    int count = 0;


    SDL_JoystickID* ids =
        SDL_GetJoysticks(&count);


    if (count == 0)
        return false;



    joystick =
        SDL_OpenJoystick(ids[0]);


    SDL_free(ids);



    if (!joystick)
        return false;



    return true;
}



bool Wheel::Update()
{

    SDL_UpdateJoysticks();



    //--------------------------------
    // Ejes
    //--------------------------------

    Sint16 ejeVolante =
        SDL_GetJoystickAxis(
            joystick,
            0);


    Sint16 ejeAcelerador =
        SDL_GetJoystickAxis(
            joystick,
            1);


    Sint16 ejeFreno =
        SDL_GetJoystickAxis(
            joystick,
            2);


    Sint16 ejeEmbrague =
        SDL_GetJoystickAxis(
            joystick,
            3);



    float volante =
        ejeVolante / 32767.0f;



    servo =
        100 -
        (int)(volante * 30);



    if (servo < 70)
        servo = 70;


    if (servo > 130)
        servo = 130;




    throttle =
        (32767 - ejeAcelerador)
        * 255 / 65535;



    brake =
        (32767 - ejeFreno)
        * 255 / 65535;



    clutch =
        (32767 - ejeEmbrague)
        * 255 / 65535;




    //--------------------------------
    // Marchas
    //--------------------------------

    gear = 0;



    if (SDL_GetJoystickButton(
        joystick,
        12))
    {
        gear = 1;
    }
    else if (SDL_GetJoystickButton(
        joystick,
        13))
    {
        gear = 2;
    }
    else if (SDL_GetJoystickButton(
        joystick,
        14))
    {
        gear = 3;
    }
    else if (SDL_GetJoystickButton(
        joystick,
        15))
    {
        gear = 4;
    }
    else if (SDL_GetJoystickButton(
        joystick,
        16))
    {
        gear = 5;
    }
    else if (SDL_GetJoystickButton(
        joystick,
        17))
    {
        gear = 6;
    }




    //--------------------------------
    // Encendido R2
    // Botón 6
    //--------------------------------

    bool r2 =
        SDL_GetJoystickButton(
            joystick,
            6);



    // Detecta solo el momento de pulsación

    if (r2 && !lastR2)
    {
        ignition =
            !ignition;
    }


    lastR2 = r2;



    return true;
}




int Wheel::GetServo()
{
    return servo;
}



int Wheel::GetThrottle()
{
    return throttle;
}



int Wheel::GetBrake()
{
    return brake;
}



int Wheel::GetClutch()
{
    return clutch;
}



int Wheel::GetGear()
{
    return gear;
}



bool Wheel::GetIgnition()
{
    return ignition;
}