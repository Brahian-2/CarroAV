#pragma once

#include <SDL3/SDL.h>


class EngineSound
{

public:

    bool Init();


    void SetEnabled(
        bool estado);


    void SetThrottle(
        int valor);


    float GenerateSample();



private:

    float fase = 0.0f;


    float frecuencia = 120.0f;


    int throttle = 0;


    float rpmSuave = 900.0f;



    bool activo = false;



    //--------------------------------
    // ARRANQUE WAV
    //--------------------------------

    SDL_AudioStream* startStream = nullptr;


    Uint8* startBuffer = nullptr;


    Uint32 startLength = 0;


    SDL_AudioSpec startSpec{};



    bool arrancando = false;

};