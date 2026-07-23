#pragma once

#include <SDL3/SDL.h>


class EngineSound
{

public:

    bool Init();

    void SetEnabled(bool estado);

    void SetThrottle(int valor);
    void SetRPM(int rpm);

    void Close();



private:

    friend void AudioCallback(
        void* userdata,
        SDL_AudioStream* stream,
        int additional_amount,
        int total_amount);



    // Audio principal

    SDL_AudioDeviceID device = 0;

    SDL_AudioStream* stream = nullptr;



    // Motor seno

    float fase = 0.0f;

    float frecuencia = 120.0f;

    int throttle = 0;

    int rpmActual = 900;

    float rpmSuave = 900;

    // Estado

    bool activo = false;



    // -------------------------
    // Arranque WAV
    // -------------------------

    SDL_AudioStream* startStream = nullptr;


    Uint8* startBuffer = nullptr;

    Uint32 startLength = 0;


    SDL_AudioSpec startSpec{};


    bool arrancando = false;


};