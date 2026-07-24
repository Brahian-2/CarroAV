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

    using Clock =
        std::chrono::steady_clock;

    using namespace std::chrono_literals;



    //---------------------------------
    // SDL
    //---------------------------------

    if (!SDL_Init(
        SDL_INIT_JOYSTICK |
        SDL_INIT_AUDIO))
    {
        std::cout
            << "Error SDL: "
            << SDL_GetError()
            << std::endl;

        return -1;
    }




    //---------------------------------
    // Volante
    //---------------------------------

    Wheel wheel;


    if (!wheel.Init())
    {

        std::cout
            << "No se encontro G923"
            << std::endl;


        SDL_Quit();

        return -1;

    }





    //---------------------------------
    // Sonido motor
    //---------------------------------

    EngineSound motor;


    if (!motor.Init())
    {
        std::cout
            << "Error sonido"
            << std::endl;
    }






    //---------------------------------
    // ESP32
    //---------------------------------

    UdpSender wifi;


    if (!wifi.Open(
        "192.168.4.1",
        4210))
    {

        std::cout
            << "Error UDP"
            << std::endl;


        SDL_Quit();

        return -1;

    }




    std::cout
        << "Sistema iniciado"
        << std::endl;





    //---------------------------------
    // Variables motor
    //---------------------------------

    bool motorCalado = false;

    bool pedalBloqueado = false;
    int gearAnterior = 0;
    bool ignitionAnterior = false;

    float embragueAnterior = 0.0f;

    bool midiendoSalida = false;

auto inicioSalida =
    Clock::now();

float tiempoSalida = 0.0f;

    auto tiempoEmbrague =
        Clock::now();

    float rpmMotor = 1200.0f;

    bool mensajeApagadoMostrado = false;
    bool embragueSalidaCorrecta = false;

    bool contandoRalentí = false;

    auto inicioRalentí =
        Clock::now();
    float cargaEmbrague = 0.0f;

    float cargaMotor = 0.0f;

    bool carroMoviendose = false;

    const uint8_t RALENTI = 35;


    const float EMBRAGUE_PISADO = 0.70f;



    uint8_t throttleSalida = 0;





    //---------------------------------
    // Temporizadores
    //---------------------------------

    auto siguienteEnvio =
        Clock::now();


    auto siguienteInfo =
        Clock::now();







    //---------------------------------
    // LOOP
    //---------------------------------

    while (
        (GetAsyncKeyState(VK_ESCAPE) & 0x8000) == 0)
    {


        wheel.Update();





        //---------------------------------
        // Lectura controles
        //---------------------------------

        bool ignitionActual =
            wheel.GetIgnition();



        int pedal =
            wheel.GetThrottle();



        int clutchRaw =
            wheel.GetClutch();

        if (clutchRaw > 240)
        {

            embragueSalidaCorrecta = false;

        }

        int gear =
            wheel.GetGear();

        bool cambioSinEmbrague = false;


        // Detectar entrada de marcha sin embrague

        if (
            gear != gearAnterior &&
            gear > 0 &&
            clutchRaw < 10
            )
        {
            cambioSinEmbrague = true;
        }

        gearAnterior = gear;

        if (gear > 4)
        {
            gear = 0;
        }




        //---------------------------------
        // Embrague
        //---------------------------------

        float embrague =
            1.0f -
            (clutchRaw / 255.0f);

        // Detectar soltada rápida del embrague

        auto ahoraEmbrague =
            Clock::now();


        float tiempo =
            std::chrono::duration<float>(
                ahoraEmbrague - tiempoEmbrague)
            .count();



        float velocidadSoltar = 0;


        if (tiempo > 0)
        {
            velocidadSoltar =
                (embrague - embragueAnterior)
                /
                tiempo;
        }



        bool soltadaBrusca =
            velocidadSoltar > 1.5f;



        embragueAnterior =
            embrague;


        tiempoEmbrague =
            ahoraEmbrague;



        bool embraguePisado =
            embrague < EMBRAGUE_PISADO;








        //---------------------------------
        // Encendido R2
        //---------------------------------

        if (ignitionActual &&
            !ignitionAnterior)
        {

            // Si está en neutro puede arrancar sin embrague
            bool puedeArrancar =
                (gear == 0) ||
                embraguePisado;



            if (puedeArrancar)
            {

                motorCalado = false;

                pedalBloqueado = false;

                rpmMotor = 1200.0f;

                mensajeApagadoMostrado = false;

                std::cout
                    << "\nARRANQUE!"
                    << std::endl;

            }
            else
            {

                std::cout
                    << "\nPise embrague para arrancar"
                    << std::endl;

            }

        }

        ignitionAnterior =
            ignitionActual;








        //---------------------------------
        // Punto friccion embrague
        //---------------------------------

        float zonaFriccion = 0.0f;



        if (embrague > 0.40f &&
            embrague < 0.85f)
        {

            zonaFriccion =
                (embrague - 0.40f)
                /
                0.45f;

        }
        else if (embrague >= 0.85f)
        {

            zonaFriccion = 1.0f;

        }







        //---------------------------------
        // Carga transmisión
        //---------------------------------

        if (gear > 0)
        {

            cargaEmbrague =
                zonaFriccion * 100.0f;


        }
        else
        {

            cargaEmbrague = 0.0f;

        }

        //---------------------------------
// Simulación RPM REAL
//---------------------------------

        if (ignitionActual &&
            !motorCalado)
        {

            float rpmObjetivo =
                1200.0f +
                pedal * 25.0f;


            cargaMotor = 0.0f;

            // El embrague conecta el motor con las ruedas

            if (gear > 0 &&
                embrague > 0.75f)
            {

                float caidaEmbrague =
                    (embrague - 0.75f)
                    *
                    500.0f;


                rpmObjetivo -=
                    caidaEmbrague;

            }

            //---------------------------------
            // Carga de transmisión
            //---------------------------------

            if (gear > 0)
            {

                // Solo carga cuando embrague está soltando
                // o totalmente conectado

                if (embrague > 0.75f)
                {

                    switch (gear)
                    {

                    case 1:
                        cargaMotor = 120.0f;
                        break;


                    case 2:
                        cargaMotor = 260.0f;
                        break;


                    case 3:
                        cargaMotor = 420.0f;
                        break;


                    case 4:
                        cargaMotor = 200.0f;
                        break;

                    }

                    // Golpe por soltar embrague rápido

                    if (soltadaBrusca)
                    {

                        switch (gear)
                        {

                        case 1:
                            cargaMotor += 700.0f;
                            break;


                        case 2:
                            cargaMotor += 1000.0f;
                            break;


                        case 3:
                            cargaMotor += 1400.0f;
                            break;


                        case 4:
                            cargaMotor += 800.0f;
                            break;

                        }

                    }
                    // Si está frenado sin embrague
                    // aumenta mucho la carga

                    if (wheel.GetBrake() > 50)
                    {
                        cargaMotor *= 3.0f;
                    }


                }

            }



            rpmObjetivo -= cargaMotor;



            //---------------------------------
            // El motor intenta sostener ralentí
            //---------------------------------

            //---------------------------------
            // Ralentí solamente sin carga
            //---------------------------------



            //---------------------------------
            // Movimiento suave de RPM
            //---------------------------------

            if (rpmMotor > rpmObjetivo)
            {

                if (cargaMotor > 500.0f)
                {
                    rpmMotor -= 20.0f;
                }
                else
                {
                    rpmMotor -= 6.0f;
                }

            }
            else
            {

                rpmMotor +=
                    (rpmObjetivo - rpmMotor)
                    * 0.05f;

            }

            //---------------------------------
            // Confirmar ralentí estable
            //---------------------------------

            if (
                rpmMotor >= 990.0f &&
                rpmMotor <= 1080.0f &&
                gear > 0
                )
            {

                if (!contandoRalentí)
                {

                    contandoRalentí = true;

                    inicioRalentí =
                        Clock::now();

                }


                float tiempoRalentí =
                    std::chrono::duration<float>(
                        Clock::now() - inicioRalentí)
                    .count();



                if (tiempoRalentí >= 0.5f || (int)throttleSalida > 40)
                {

                    embragueSalidaCorrecta = true;


                }

            }
            else
            {

                contandoRalentí = false;

            }

        }
        


        //---------------------------------
// Validar salida correcta
//---------------------------------

        if (
            (rpmMotor >= 990.0f &&
            rpmMotor <= 1010.0f &&
            gear > 0
            )|| (throttleSalida > 40))
        {
            embragueSalidaCorrecta = true;
        }



        // Reset al pisar completamente embrague

        if (clutchRaw > 240)
        {
            embragueSalidaCorrecta = false;
        }

        //---------------------------------
        // Calado motor
        //---------------------------------

        //---------------------------------
// Calado por carga de embrague
//---------------------------------

        bool embragueConectado =
            embrague > 0.85f;


        bool motorAhogado =
            (
                gear > 0 &&
                embragueConectado &&
                rpmMotor < 800.0f
                );



        bool debeApagarse =
            (
                (
                    gear > 0 &&
                    embragueConectado &&
                    !embragueSalidaCorrecta
                    )
                ||
                cambioSinEmbrague
                ||
                motorAhogado
                )
            &&
            !motorCalado
            &&
            ignitionActual
            &&
            !mensajeApagadoMostrado;



        if (debeApagarse)
        {

            motorCalado = true;

            pedalBloqueado = true;

            rpmMotor = 0;


            std::cout
                << "\nMOTOR APAGADO"
                << std::endl;


            mensajeApagadoMostrado = true;

        }
        //---------------------------------
        // Sonido
        //---------------------------------

        motor.SetEnabled(
            ignitionActual &&
            !motorCalado);


        if (motorCalado)
        {
            motor.SetRPM(0);
        }
        else
        {
            motor.SetRPM(
                (int)rpmMotor);
        }


        //---------------------------------
        // Enviar ESP32
        //---------------------------------

        auto ahora =
            Clock::now();

        if (ahora >= siguienteEnvio)
        {

            siguienteEnvio =
                ahora + 10ms;




            uint8_t servo =
                wheel.GetServo();



            uint8_t gearSalida =
                gear;




            throttleSalida = 0;





            if (pedalBloqueado)
            {

                throttleSalida = 0;

            }
            else if (ignitionActual &&
                !motorCalado)
            {

                if (gear == 0)
                {
                    throttleSalida = 0;
                }
                else if (clutchRaw > 240)
                {
                    throttleSalida = 0;
                }
                else if (pedal < RALENTI)
                {
                    throttleSalida = RALENTI;
                }
                else
                {
                    throttleSalida = pedal;
                }

            }
            else
            {

                throttleSalida = 0;

            }






            wifi.Send(

                servo,

                throttleSalida,

                wheel.GetBrake(),

                wheel.GetClutch(),

                gearSalida,

                ignitionActual &&
                !motorCalado

            );

        }









        //---------------------------------
        // Consola
        //---------------------------------

        if (ahora >= siguienteInfo)
        {

            siguienteInfo =
                ahora + 100ms;



            std::cout

                << "\rDIR:"
                << (int)wheel.GetServo()

                << " RPM:"
                << (int)rpmMotor

                << " T:"
                << (int)throttleSalida

                << " CL:"
                << clutchRaw

                << " G:"
                << gear

                << "      "
                << std::flush;


        }





        std::this_thread::yield();

    }





    wifi.Close();

    motor.Close();


    SDL_Quit();


    return 0;

}