#include "SerialSender.h"
#include <iostream>
#include <chrono>
#include <thread>
#include <Windows.h>
#include <SDL3/SDL.h>
#include "Wheel.h"
#include "EngineSound.h"
#include "AudioMixer.h"

using Clock =
std::chrono::steady_clock;
using namespace std::chrono_literals;


//---------------------------------
// Estado carro
//---------------------------------

struct Carro
{
    bool motorCalado = false;
    bool pedalBloqueado = false;
    bool ignitionAnterior = false;
    bool mensajeApagadoMostrado = false;
    bool embragueSalidaCorrecta = false;
    int gearAnterior = 0;
    float rpmMotor = 1200;
};

//---------------------------------
// ACTUALIZAR CARRO
//---------------------------------

void actualizarCarro(Wheel& wheel,SerialSender& serial,int numeroCarro,EngineSound& motor, Carro& carro)
{
    wheel.Update();
    //---------------------------------
    // DATOS CONTROL
    //---------------------------------

    bool ignitionActual =
        wheel.GetIgnition();

    int pedal =
        wheel.GetThrottle();

    int brake =
        wheel.GetBrake();

    int clutch =
        wheel.GetClutch();

    int gear =
        wheel.GetGear();

    int boton =
        wheel.GetButton();

    float embrague =
        1.0f -
        (clutch / 255.0f);


    bool embragueConectado =
        embrague > 0.85f;



    bool cambioSinEmbrague =
        (
            gear != carro.gearAnterior &&
            gear > 0 &&
            clutch < 10
            );


    if (gear != carro.gearAnterior)
    {
        carro.embragueSalidaCorrecta = false;
    }
    carro.gearAnterior = gear;

    // Detectar salida correcta

    if (
        gear > 0 &&
        pedal > 20 &&
        clutch > 80 &&
        clutch < 180
        )
    {
        carro.embragueSalidaCorrecta = true;
    }

    bool malaSalida =
        (
            gear > 0 &&
            clutch < 20 &&
            pedal < 40 &&
            !carro.embragueSalidaCorrecta
            );

    // Frenar en marcha sin pisar embrague ni acelerador
    bool frenadoMotor =
        (
            gear > 0 &&
            brake > 50 &&
            pedal < 20 &&
            clutch < 30
            );

    if (
        malaSalida ||
        cambioSinEmbrague ||
        frenadoMotor
        )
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
    // ARRANQUE
    bool pulsacionIgnition =
        ignitionActual &&
        !carro.ignitionAnterior;


    if (pulsacionIgnition)
    {

        carro.motorCalado = false;

        carro.pedalBloqueado = false;

        carro.embragueSalidaCorrecta = false;

        carro.mensajeApagadoMostrado = false;

        carro.rpmMotor = 1200;


        std::cout
            << "\nMOTOR ENCENDIDO"
            << std::endl;

    }


    carro.ignitionAnterior = ignitionActual;

    //---------------------------------
    // RPM SIMULADAS
    //---------------------------------

    if (
        ignitionActual &&
        !carro.ignitionAnterior
        )
    {

        carro.motorCalado = false;
        carro.pedalBloqueado = false;
        carro.embragueSalidaCorrecta = false;
        carro.mensajeApagadoMostrado = false;

        std::cout
            << "\nARRANQUE"
            << std::endl;

    }

    //---------------------------------
    // AUDIO
    //---------------------------------

    motor.SetEnabled(
        ignitionActual &&
        !carro.motorCalado
    );


    if (carro.motorCalado)
    {
        motor.SetThrottle(0);
    }
    else
    {
        motor.SetThrottle(pedal);
    }

    //---------------------------------
    // IMPORTANTE
    // NO BLOQUEAR PEDAL
    //---------------------------------

    uint8_t throttleSalida = 0;


    if (
        !carro.motorCalado &&
        ignitionActual
        )
    {
        throttleSalida = pedal;
    }

    //---------------------------------
    // DEBUG
    //---------------------------------

    std::cout
        << "\rCARRO "
        << numeroCarro

        << " SERVO:"
        << wheel.GetServo()

        << " TH:"
        << pedal

        << " BR:"
        << brake

        << " CL:"
        << clutch

        << " G:"
        << gear

        << " IGN:"
        << ignitionActual

        << "     "
        << std::flush;

    //---------------------------------
    // ENVIO SERIAL
    //---------------------------------
    serial.Send(numeroCarro,wheel.GetServo(), throttleSalida, brake, clutch,gear,ignitionActual, boton);
}

//---------------------------------
// MAIN
//---------------------------------

int main()
{
    if (!SDL_Init(SDL_INIT_JOYSTICK | SDL_INIT_AUDIO))
    {
        std::cout
            << "Error SDL "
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
            << "No se encontro volante 1"
            << std::endl;
        return -1;

    }

    if (!wheel2.Init(1))
    {
        std::cout
            << "No se encontro volante 2"
            << std::endl;
        return -1;
    }

    //---------------------------------
    // AUDIO
    //---------------------------------

    EngineSound motor1;
    EngineSound motor2;

    motor1.Init();
    motor2.Init();

    AudioMixer mixer;
    mixer.Init(&motor1,&motor2);

    //---------------------------------
    // SERIAL
    //---------------------------------
    SerialSender serial;

    if (!serial.Open("COM3"))
    {
        return -1;
    }

    //---------------------------------
    // CARROS
    //---------------------------------

    Carro carro1;
    Carro carro2;

    std::cout
        << "\nSistema doble iniciado\n";

    //---------------------------------
    // LOOP
    //---------------------------------

    while ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) == 0)
    {
        actualizarCarro(wheel1, serial, 1, motor1, carro1);
        actualizarCarro(wheel2, serial, 2, motor2, carro2);
        std::this_thread::sleep_for(10ms);
    }

    //---------------------------------
    // CIERRE
    //---------------------------------

    serial.Close();
    mixer.Close();
    SDL_Quit();
    return 0;
}