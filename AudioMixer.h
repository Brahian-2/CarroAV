#pragma once

#include <SDL3/SDL.h>

#include "EngineSound.h"


class AudioMixer
{

public:

    bool Init(
        EngineSound* motor1,
        EngineSound* motor2
    );


    void Close();



private:

    friend void AudioCallback(
        void* userdata,
        SDL_AudioStream* stream,
        int additional_amount,
        int total_amount
    );


    SDL_AudioDeviceID device = 0;

    SDL_AudioStream* stream = 0;


    EngineSound* carro1 = nullptr;

    EngineSound* carro2 = nullptr;

};