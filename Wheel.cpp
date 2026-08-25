#include "Wheel.h"
#include <iostream>


//==================================================
// CONVERTIR PEDALES G923
// Sin presionar  = +32767
// Presionado     = -32768
// Salida         = 0 - 255
//==================================================

int convertirPedalG923(int valor)
{

    int salida =
        ((long)(32767 - valor) * 255) / 65535;

    if (salida < 5)
        salida = 0;

    if (salida > 255)
        salida = 255;
    return salida;
}

//==================================================
// INICIALIZAR VOLANTE
//==================================================

bool Wheel::Init(int numero)
{
    int count = 0;
    SDL_JoystickID* ids =
        SDL_GetJoysticks(&count);

    if (count <= numero)
    {
        SDL_free(ids);
        return false;
    }

    joystick =
        SDL_OpenJoystick(
            ids[numero]
        );
    SDL_free(ids);

    if (!joystick)
        return false;

    std::cout
        << "Volante conectado #"
        << numero + 1
        << std::endl;

    std::cout
        << "Nombre: "
        << SDL_GetJoystickName(joystick)
        << std::endl;
    return true;
}

//==================================================
// ACTUALIZAR DATOS
//==================================================

bool Wheel::Update()
{
    SDL_UpdateJoysticks();
    //--------------------------------
    // EJES
    //--------------------------------

    Sint16 ejeVolante =
        SDL_GetJoystickAxis(
            joystick,
            0
        );

    Sint16 ejeAcelerador =
        SDL_GetJoystickAxis(
            joystick,
            1
        );

    Sint16 ejeFreno =
        SDL_GetJoystickAxis(
            joystick,
            2
        );

    Sint16 ejeEmbrague =
        SDL_GetJoystickAxis(
            joystick,
            3
        );

    //--------------------------------
    // DIRECCION
    //--------------------------------
    servo =
        130 -
        ((long)(ejeVolante + 32768) * 60)
        / 65535;

    if (servo < 70)
        servo = 70;

    if (servo > 130)
        servo = 130;

    //--------------------------------
    // PEDALES
    //--------------------------------

    throttle =
        convertirPedalG923(
            ejeAcelerador
        );

    brake =
        convertirPedalG923(
            ejeFreno
        );

    clutch =
        convertirPedalG923(
            ejeEmbrague
        );

    //--------------------------------
    // DEBUG PEDALES (opcional)
    //--------------------------------

    /*
    std::cout
    << "TH:"
    << throttle
    << " BR:"
    << brake
    << " CL:"
    << clutch
    << std::endl;
    */

    //--------------------------------
    // BOTON GENERAL
    //--------------------------------

    button = -1;
    int cantidadBotones =
        SDL_GetNumJoystickButtons(
            joystick
        );

    for (int i = 0;i < cantidadBotones;i++)
    {

        if (
            SDL_GetJoystickButton(
                joystick,
                i
            )
            )
        {

            button = i;

            break;

        }

    }

    // Solo mostrar cuando cambia

    if (button != lastButton)
    {
        if (button >= 0)
        {

            std::cout
                << "BOTON PRESIONADO: "
                << button
                << std::endl;

        }
        lastButton = button;
    }

    //--------------------------------
    // MARCHAS
    //--------------------------------

    gear = 0;
    if (
        SDL_GetJoystickButton(
            joystick,
            12
        )
        )
    {
        gear = 1;
    }

    else if (
        SDL_GetJoystickButton(
            joystick,
            13
        )
        )
    {
        gear = 2;
    }

    else if (
        SDL_GetJoystickButton(
            joystick,
            14
        )
        )
    {
        gear = 3;
    }

    else if (
        SDL_GetJoystickButton(
            joystick,
            15
        )
        )
    {
        gear = 4;
    }

    else if (
        SDL_GetJoystickButton(
            joystick,
            16
        )
        )
    {
        gear = 5;
    }

    else if (
        SDL_GetJoystickButton(
            joystick,
            17
        )
        )
    {
        gear = 6;
    }

    //--------------------------------
    // ENCENDIDO MOTOR
    // Botón 6
    //--------------------------------

    bool r2 =
        SDL_GetJoystickButton(
            joystick,
            6
        );

    if (
        r2 &&
        !lastR2
        )
    {

        ignition =
            !ignition;
    }
    lastR2 = r2;
    return true;
}

//==================================================
// GETTERS
//==================================================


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

int Wheel::GetButton()
{
    return button;
}