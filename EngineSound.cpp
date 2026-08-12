#include "EngineSound.h"

#include <cmath>
#include <iostream>



//--------------------------------
// INICIALIZAR
//--------------------------------

bool EngineSound::Init()
{

    SDL_AudioSpec salida{};


    salida.freq = 48000;

    salida.format = SDL_AUDIO_F32;

    salida.channels = 1;



    if (SDL_LoadWAV(
        "sounds/arranque.wav",
        &startSpec,
        &startBuffer,
        &startLength))
    {


        startStream =
            SDL_CreateAudioStream(
                &startSpec,
                &salida
            );



        std::cout
            << "Arranque cargado: "
            << startLength
            << " bytes"
            << std::endl;


    }
    else
    {

        std::cout
            << "Error arranque.wav: "
            << SDL_GetError()
            << std::endl;

    }


    return true;

}



//--------------------------------
// ENCENDER/APAGAR
//--------------------------------

void EngineSound::SetEnabled(
    bool estado)
{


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
                << "ARRANQUE MOTOR"
                << std::endl;

        }

    }



    if (!estado)
    {

        arrancando = false;

    }



    activo = estado;


}




//--------------------------------
// ACELERADOR
//--------------------------------

void EngineSound::SetThrottle(
    int valor)
{

    throttle = valor;

}



//--------------------------------
// GENERAR SONIDO
//--------------------------------

float EngineSound::GenerateSample()
{


    //--------------------------------
    // ARRANQUE
    //--------------------------------

    if (arrancando)
    {


        float muestra = 0;



        int datos =
            SDL_GetAudioStreamData(
                startStream,
                &muestra,
                sizeof(float)
            );



        if (datos > 0)
        {

            return muestra;

        }
        else
        {

            arrancando = false;

        }


    }



    //--------------------------------
    // APAGADO
    //--------------------------------

    if (!activo)
    {

        return 0.0f;

    }




    //--------------------------------
    // RALENTI MOTOR
    //--------------------------------


    float rpmObjetivo =
        900.0f +
        throttle * 20.0f;



    rpmSuave +=
        (rpmObjetivo - rpmSuave)
        * 0.05f;



    frecuencia =
        (rpmSuave / 60.0f)
        * 4.0f;




    float onda =
        sinf(
            fase *
            6.283185f);



    onda +=
        0.35f *
        sinf(
            fase *
            12.56637f);



    onda +=
        0.15f *
        sinf(
            fase *
            18.84955f);




    fase +=
        frecuencia /
        48000.0f;



    if (fase >= 1)
        fase -= 1;



    return onda * 0.12f;

}