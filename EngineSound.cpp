#include "EngineSound.h"

#include <cmath>
#include <vector>
#include <iostream>


bool EngineSound::Init()
{

    SDL_AudioSpec spec{};


    spec.freq = 48000;

    spec.format = SDL_AUDIO_F32;

    spec.channels = 1;



    device =
        SDL_OpenAudioDevice(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
            &spec);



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
            &spec,
            &spec);



    if (!stream)
    {
        std::cout
            << "Error creando stream: "
            << SDL_GetError()
            << std::endl;

        return false;
    }



    SDL_BindAudioStream(
        device,
        stream);



    SDL_ResumeAudioDevice(
        device);



    return true;
}



void EngineSound::Update(
    int throttle)
{

    if (!activo)
        return;



    // RPM del motor
    // T=35 aproximadamente ralentí

    float rpmObjetivo =
        900.0f +
        (throttle - 35) * 22.0f;



    if (rpmObjetivo < 900)
        rpmObjetivo = 900;



    frecuencia +=
        (
            ((rpmObjetivo / 60.0f) * 4.0f)
            -
            frecuencia
            )
        * 0.25f;



    const int muestras = 96;



    std::vector<float> buffer(
        muestras);



    for (int i = 0;i < muestras;i++)
    {

        float onda =
            sinf(
                fase *
                6.283185f);



        onda +=
            0.4f *
            sinf(
                fase *
                12.56637f);



        buffer[i] =
            onda * 0.15f;



        fase +=
            frecuencia /
            48000.0f;



        if (fase >= 1.0f)
            fase -= 1.0f;

    }



    SDL_PutAudioStreamData(
        stream,
        buffer.data(),
        muestras * sizeof(float));

}



void EngineSound::SetEnabled(
    bool estado)
{

    activo = estado;

}



void EngineSound::Close()
{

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