#include "UdpSender.h"

#include <iostream>
#include <chrono>
#include <thread>
#include <Windows.h>
#include <algorithm>

#include <SDL3/SDL.h>

#include "Wheel.h"

#include "EngineSound.h"
#include "AudioMixer.h"


using Clock =
std::chrono::steady_clock;


using namespace std::chrono_literals;



//---------------------------------
// Estado independiente de cada carro
//---------------------------------

struct Carro
{

    bool motorCalado = false;

    bool pedalBloqueado = false;

    bool ignitionAnterior = false;


    bool mensajeApagadoMostrado = false;


    bool embragueSalidaCorrecta = false;


    bool contandoRalentí = false;



    float rpmMotor = 1200.0f;


    float cargaMotor = 0.0f;


    float cargaEmbrague = 0.0f;



    float embragueAnterior = 0.0f;


    int gearAnterior = 0;


    Clock::time_point inicioRalentí;

    Clock::time_point tiempoEmbrague;



};




//---------------------------------
// PROCESAR UN CARRO
//---------------------------------

void actualizarCarro(
    Wheel& wheel,
    UdpSender& wifi,
    EngineSound& motor,
    Carro& carro);


void actualizarCarro(
    Wheel& wheel,
    UdpSender& wifi,
    EngineSound& motor,
    Carro& carro)
{

    const uint8_t RALENTI = 35;

    const float EMBRAGUE_PISADO = 0.70f;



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


    int gear =
        wheel.GetGear();



    if (gear > 6)
    {
        gear = 0;
    }







    //---------------------------------
    // Embrague
    //---------------------------------

    float embrague =
        1.0f -
        (clutchRaw / 255.0f);



    auto ahoraEmbrague =
        Clock::now();



    float tiempo =
        std::chrono::duration<float>(
            ahoraEmbrague -
            carro.tiempoEmbrague)
        .count();



    float velocidadSoltar = 0;


    if (tiempo > 0)
    {

        velocidadSoltar =
            (embrague -
                carro.embragueAnterior)
            /
            tiempo;

    }



    bool soltadaBrusca =
        velocidadSoltar > 1.5f;



    carro.embragueAnterior =
        embrague;


    carro.tiempoEmbrague =
        ahoraEmbrague;



    bool embraguePisado =
        embrague < EMBRAGUE_PISADO;

    if (
        gear > 0 &&
        embrague < 0.85f &&
        carro.rpmMotor > 900 &&
        pedal > 20
        )
    {
        carro.embragueSalidaCorrecta = true;
    }


    // Reiniciar cuando vuelve a pisar embrague
    if (clutchRaw > 240)
    {
        carro.embragueSalidaCorrecta = false;
    }

    //---------------------------------
    // Encendido
    //---------------------------------

    if (
        ignitionActual &&
        !carro.ignitionAnterior)
    {

        bool puedeArrancar =
            (gear == 0) ||
            embraguePisado;


        if (puedeArrancar)
        {

            carro.motorCalado = false;

            carro.pedalBloqueado = false;

            carro.rpmMotor = 1200;

            carro.mensajeApagadoMostrado = false;


            std::cout
                << "\nARRANQUE"
                << std::endl;

        }

    }


    carro.ignitionAnterior =
        ignitionActual;




    //---------------------------------
    // Simulación RPM
    //---------------------------------

    if (
        ignitionActual &&
        !carro.motorCalado)
    {


        float rpmObjetivo =
            1200.0f +
            pedal * 25.0f;



        carro.cargaMotor = 0;



        if (
            gear > 0 &&
            embrague > 0.75f)
        {

            rpmObjetivo -=
                (embrague - 0.75f)
                * 500;

        }



        //---------------------------------
        // Carga transmisión
        //---------------------------------

        if (
            gear > 0 &&
            embrague > 0.75f)
        {


            switch (gear)
            {

            case 1:
                carro.cargaMotor = 120;
                break;


            case 2:
                carro.cargaMotor = 260;
                break;


            case 3:
                carro.cargaMotor = 420;
                break;


            case 4:
                carro.cargaMotor = 200;
                break;

            }



            if (soltadaBrusca)
            {

                carro.cargaMotor +=
                    gear * 300;

            }


            if (
                wheel.GetBrake() > 50)
            {
                carro.cargaMotor *= 3;
            }


        }



        rpmObjetivo -=
            carro.cargaMotor;



        //---------------------------------
        // Movimiento RPM
        //---------------------------------

        if (
            carro.rpmMotor >
            rpmObjetivo)
        {

            if (carro.cargaMotor > 500)
                carro.rpmMotor -= 20;

            else
                carro.rpmMotor -= 6;

        }
        else
        {

            carro.rpmMotor +=
                (rpmObjetivo -
                    carro.rpmMotor)
                * 0.05f;

        }


    }

    //---------------------------------
// Cambio sin embrague
//---------------------------------

    bool cambioSinEmbrague = false;


    // Guardar la marcha anterior antes de cambiar
    int gearLeido = gear;


    if (gearLeido > 6)
    {
        gearLeido = 0;
    }


    // Detectar cambio sin embrague
    if (
        gearLeido != carro.gearAnterior &&
        gearLeido > 0 &&
        clutchRaw < 10
        )
    {
        cambioSinEmbrague = true;

        std::cout
            << "\nCAMBIO SIN EMBRAGUE"
            << std::endl;
    }


    carro.gearAnterior = gearLeido;


    gear = gearLeido;

    //---------------------------------
    // Apagado
    //---------------------------------

    bool embragueConectado =
        embrague > 0.85f;



    bool motorAhogado =
        (
            gear > 0 &&
            embragueConectado &&
            carro.rpmMotor < 800
            );



    bool debeApagarse = ((gear > 0 && embragueConectado && !carro.embragueSalidaCorrecta)

        ||

        cambioSinEmbrague

        ||

        motorAhogado
        )
        ;

    if (debeApagarse && !carro.motorCalado)
    {

        carro.motorCalado = true;

        carro.pedalBloqueado = true;

        carro.rpmMotor = 0;


        if (!carro.mensajeApagadoMostrado)
        {
            std::cout
                << "\nMOTOR APAGADO"
                << std::endl;

            carro.mensajeApagadoMostrado = true;
        }

    }
    //---------------------------------
    // Confirmar salida correcta
    //---------------------------------

    if (
        (carro.rpmMotor >= 990.0f &&
            carro.rpmMotor <= 1010.0f &&
            gear > 0)

        ||

        (pedal > 40)
        )
    {
        carro.embragueSalidaCorrecta = true;
    }


    // Reset al pisar embrague completamente

    if (clutchRaw > 240)
    {
        carro.embragueSalidaCorrecta = false;
    }

    //---------------------------------
    // Sonido
    //---------------------------------

    motor.SetEnabled(
        ignitionActual &&
        !carro.motorCalado
    );



    motor.SetThrottle(
        pedal
    );



    //---------------------------------
    // Enviar ESP32
    //---------------------------------

    uint8_t throttleSalida = 0;



    if (
        !carro.pedalBloqueado &&
        ignitionActual &&
        !carro.motorCalado)
    {

        if (
            gear > 0 &&
            clutchRaw <= 240)
        {

            if (pedal < RALENTI)
                throttleSalida = RALENTI;

            else
                throttleSalida = pedal;

        }

    }



    wifi.Send(

        wheel.GetServo(),

        throttleSalida,

        wheel.GetBrake(),

        wheel.GetClutch(),

        gear,

        ignitionActual &&
        !carro.motorCalado

    );

}


int main()
{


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
    // VOLANTES
    //---------------------------------

    Wheel wheel1;

    Wheel wheel2;



    if (!wheel1.Init(0))
    {

        std::cout
            << "No se encontro G923 carro 1"
            << std::endl;


        SDL_Quit();

        return -1;

    }



    if (!wheel2.Init(1))
    {

        std::cout
            << "No se encontro G923 carro 2"
            << std::endl;


        SDL_Quit();

        return -1;

    }



    //---------------------------------
    // SONIDO
    //---------------------------------

    EngineSound motor1;

    EngineSound motor2;

    motor1.Init();
    motor2.Init();


    AudioMixer mixer;



    if (!mixer.Init(
        &motor1,
        &motor2))
    {

        std::cout
            << "Error mixer audio"
            << std::endl;

    }



    //---------------------------------
    // ESP32
    //---------------------------------

    UdpSender wifi1;

    UdpSender wifi2;



    if (!wifi1.Open(
        "192.168.1.151",
        4210))
    {

        std::cout
            << "Error UDP carro 1"
            << std::endl;


        SDL_Quit();

        return -1;

    }



    if (!wifi2.Open(
        "192.168.1.150",
        4210))
    {

        std::cout
            << "Error UDP carro 2"
            << std::endl;


        SDL_Quit();

        return -1;

    }



    //---------------------------------
    // Estados
    //---------------------------------

    Carro carro1;

    Carro carro2;



    auto siguienteInfo =
        Clock::now();



    std::cout
        << "Sistema doble iniciado"
        << std::endl;
    //---------------------------------
// LOOP PRINCIPAL
//---------------------------------

    while (
        (GetAsyncKeyState(VK_ESCAPE) & 0x8000) == 0
        )
    {


        //---------------------------------
        // Actualizar carro 1
        //---------------------------------

        actualizarCarro(
            wheel1,
            wifi1,
            motor1,
            carro1
        );



        //---------------------------------
        // Actualizar carro 2
        //---------------------------------

        actualizarCarro(
            wheel2,
            wifi2,
            motor2,
            carro2
        );



        //---------------------------------
        // Información consola
        //---------------------------------

        auto ahora =
            Clock::now();


        if (ahora >= siguienteInfo)
        {

            siguienteInfo =
                ahora + 100ms;



            std::cout
                << "\r"

                << "C1 RPM:"
                << (int)carro1.rpmMotor

                << " G:"
                << wheel1.GetGear()

                << " T:"
                << wheel1.GetThrottle()


                << "     "


                << "C2 RPM:"
                << (int)carro2.rpmMotor

                << " G:"
                << wheel2.GetGear()

                << " T:"
                << wheel2.GetThrottle()


                << "          "
                << std::flush;

        }


        std::this_thread::sleep_for(
            0.5ms
        );
    }



    //---------------------------------
    // CIERRE
    //---------------------------------

    wifi1.Close();

    wifi2.Close();


    mixer.Close();


    SDL_Quit();


    return 0;

}