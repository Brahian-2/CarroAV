#include "EngineSound.h"

#include <cmath>
#include <iostream>
#include <vector>

//--------------------------------
// CALLBACK AUDIO
//--------------------------------

void AudioCallback(
    void* userdata,
    SDL_AudioStream* stream,
    int additional_amount,
    int total_amount)
{

    EngineSound* motor =
        static_cast<EngineSound*>(userdata);



    int muestras =
        additional_amount /
        sizeof(float);



    std::vector<float> buffer(
        muestras);



    //--------------------------------
    // REPRODUCIR ARRANQUE
    //--------------------------------

    if (motor->arrancando)
    {

        int datos =
            SDL_GetAudioStreamData(
                motor->startStream,
                buffer.data(),
                muestras * sizeof(float));



        if (datos > 0)
        {

            SDL_PutAudioStreamData(
                stream,
                buffer.data(),
                datos);


            return;

        }
        else
        {

            motor->arrancando = false;

        }

    }





    //--------------------------------
    // MOTOR APAGADO
    //--------------------------------

    if (!motor->activo)
    {

        SDL_PutAudioStreamData(
            stream,
            buffer.data(),
            muestras * sizeof(float));


        return;

    }




    //--------------------------------
    // CALCULO RPM
    //--------------------------------

   //--------------------------------
// RPM REAL DEL MOTOR
//--------------------------------


    float rpm =
        (float)motor->rpmActual;



    // límites

    if (rpm < 0)
        rpm = 0;


    if (rpm > 6000)
        rpm = 6000;



    // suavizado del sonido

    motor->rpmSuave +=
        (rpm - motor->rpmSuave)
        * 0.05f;



    rpm =
        motor->rpmSuave;


    motor->frecuencia =
        (rpm / 60.0f) * 4.0f;





    //--------------------------------
    // GENERAR MOTOR
    //--------------------------------

    for (int i = 0;i < muestras;i++)
    {


        float onda =
            sinf(
                motor->fase *
                6.283185f);



        onda +=
            0.35f *
            sinf(
                motor->fase *
                12.56637f);



        onda +=
            0.15f *
            sinf(
                motor->fase *
                18.84955f);



        buffer[i] =
            onda * 0.12f;



        motor->fase +=
            motor->frecuencia /
            48000.0f;



        if (motor->fase >= 1.0f)
            motor->fase -= 1.0f;


    }



    SDL_PutAudioStreamData(
        stream,
        buffer.data(),
        muestras * sizeof(float));

}







//--------------------------------
// INIT
//--------------------------------

bool EngineSound::Init()
{

    SDL_AudioSpec salida{};


    salida.freq = 48000;

    salida.format = SDL_AUDIO_F32;

    salida.channels = 1;




    device =
        SDL_OpenAudioDevice(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
            &salida);



    if (device == 0)
    {

        std::cout
            << "Error audio SDL: "
            << SDL_GetError()
            << std::endl;


        return false;

    }





    stream =
        SDL_CreateAudioStream(
            &salida,
            &salida);



    if (!stream)
        return false;




    SDL_SetAudioStreamGetCallback(
        stream,
        AudioCallback,
        this);



    SDL_BindAudioStream(
        device,
        stream);





    //--------------------------------
    // CARGAR ARRANQUE WAV
    //--------------------------------


    if (SDL_LoadWAV(
        "sounds/arranque.wav",
        &startSpec,
        &startBuffer,
        &startLength))
    {


        startStream =
            SDL_CreateAudioStream(
                &startSpec,
                &salida);



        if (startStream)
        {

            std::cout
                << "Arranque WAV cargado"
                << std::endl;

        }

    }
    else
    {

        std::cout
            << "Error cargando arranque.wav: "
            << SDL_GetError()
            << std::endl;

    }





    SDL_ResumeAudioDevice(
        device);



    return true;

}



void EngineSound::SetRPM(int rpm)
{

    rpmActual = rpm;


}



//--------------------------------
// ENCENDER/APAGAR
//--------------------------------

void EngineSound::SetEnabled(
    bool estado)
{


    // APAGADO -> ENCENDIDO

    if (estado && !activo)
    {


        if (startStream)
        {


            SDL_ClearAudioStream(
                startStream);



            SDL_PutAudioStreamData(
                startStream,
                startBuffer,
                startLength);



            arrancando = true;



            std::cout
                << "ARRANQUE!"
                << std::endl;

        }


    }





    // APAGAR

    if (!estado)
    {

        arrancando = false;

    }



    activo = estado;

}






void EngineSound::SetThrottle(
    int valor)
{

    throttle = valor;

}







//--------------------------------
// CERRAR
//--------------------------------

void EngineSound::Close()
{


    if (startBuffer)
    {

        SDL_free(
            startBuffer);


        startBuffer = nullptr;

    }




    if (startStream)
    {

        SDL_DestroyAudioStream(
            startStream);


        startStream = nullptr;

    }




    if (stream)
    {

        SDL_DestroyAudioStream(
            stream);


        stream = nullptr;

    }





    if (device)
    {

        SDL_CloseAudioDevice(
            device);


        device = 0;

    }


}