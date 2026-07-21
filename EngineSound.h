#pragma once

#include <SDL3/SDL.h>


class EngineSound
{

public:

    bool Init();

    void Update(int throttle);

    void SetEnabled(bool estado);

    void Close();


private:

    SDL_AudioDeviceID device = 0;

    SDL_AudioStream* stream = nullptr;


    float frecuencia = 120.0f;

    float fase = 0.0f;


    bool activo = false;

};