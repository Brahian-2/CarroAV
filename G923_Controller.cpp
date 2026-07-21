#include "UdpSender.h"

#include <iostream>
#include <chrono>
#include <thread>
#include <Windows.h>
#include <algorithm>

#include <SDL3/SDL.h>

#include "EngineSound.h"
#include "Wheel.h"


int main()
{
    using Clock = std::chrono::steady_clock;
    using namespace std::chrono_literals;


    //-----------------------------------------
    // Inicializar SDL
    //-----------------------------------------

    if (!SDL_Init(
        SDL_INIT_JOYSTICK |
        SDL_INIT_AUDIO))
    {
        std::cout
            << "Error iniciando SDL: "
            << SDL_GetError()
            << std::endl;

        return -1;
    }



    //-----------------------------------------
    // Volante
    //-----------------------------------------

    Wheel wheel;


    if (!wheel.Init())
    {
        std::cout
            << "No se encontro el Logitech G923."
            << std::endl;

        SDL_Quit();
        return -1;
    }



    //-----------------------------------------
    // Sonido motor
    //-----------------------------------------

    EngineSound motor;


    if (!motor.Init())
    {
        std::cout
            << "No se pudo iniciar sonido."
            << std::endl;
    }



    //-----------------------------------------
    // WiFi UDP
    //-----------------------------------------

    UdpSender wifi;


    if (!wifi.Open(
        "192.168.4.1",
        4210))
    {
        std::cout
            << "No se pudo iniciar envio UDP."
            << std::endl;

        motor.Close();
        SDL_Quit();

        return -1;
    }



    std::cout
        << "Control WiFi iniciado."
        << std::endl;


    std::cout
        << "Presiona ESC para cerrar."
        << std::endl;



    //-----------------------------------------
    // Variables
    //-----------------------------------------

    auto siguienteEnvio =
        Clock::now();


    auto siguienteImpresion =
        Clock::now();



    const uint8_t THROTTLE_RALENTI = 32;



    uint8_t throttle = 0;



    //-----------------------------------------
    // Loop principal
    //-----------------------------------------

    while (
        (GetAsyncKeyState(VK_ESCAPE) & 0x8000) == 0)
    {
        wheel.Update();
        //-------------------------------------
        // Calcular acelerador
        //-------------------------------------

        if (wheel.GetIgnition())
        {

            uint8_t pedal =
                static_cast<uint8_t>(
                    wheel.GetThrottle());


            throttle =
                (THROTTLE_RALENTI > pedal)
                ? THROTTLE_RALENTI
                : pedal;

        }
        else
        {
            throttle = 0;
        }



        //-------------------------------------
        // Sonido motor
        //-------------------------------------

        motor.SetEnabled(
            wheel.GetIgnition()
        );


        if (wheel.GetIgnition())
        {
            motor.SetThrottle(
                wheel.GetThrottle()
            );
        }



        auto ahora =
            Clock::now();



        //-------------------------------------
        // Enviar al ESP32
        //-------------------------------------

        if (ahora >= siguienteEnvio)
        {

            siguienteEnvio =
                ahora + 1ms;



            uint8_t servo =
                static_cast<uint8_t>(
                    wheel.GetServo());


            uint8_t brake =
                static_cast<uint8_t>(
                    wheel.GetBrake());


            uint8_t clutch =
                static_cast<uint8_t>(
                    wheel.GetClutch());


            uint8_t gear =
                static_cast<uint8_t>(
                    wheel.GetGear());

            wifi.Send(
                servo,
                throttle,
                brake,
                clutch,
                gear);

        }



        //-------------------------------------
        // Monitor
        //-------------------------------------

        if (ahora >= siguienteImpresion)
        {

            siguienteImpresion =
                ahora + 100ms;


            std::cout
                << "\rS:"
                << wheel.GetServo()

                << " T:"
                << (int)throttle

                << " B:"
                << wheel.GetBrake()

                << " C:"
                << wheel.GetClutch()

                << " G:"
                << wheel.GetGear()

                << " IGN:"
                << wheel.GetIgnition()

                << "        "
                << std::flush;

        }



        std::this_thread::sleep_for(
            std::chrono::microseconds(50));

    }



    //-----------------------------------------
    // Cerrar
    //-----------------------------------------

    wifi.Close();

    motor.Close();

    SDL_Quit();


    return 0;
}