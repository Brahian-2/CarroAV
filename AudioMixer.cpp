#include "AudioMixer.h"

#include <vector>
#include <iostream>



void AudioCallback(
    void* userdata,
    SDL_AudioStream* stream,
    int additional_amount,
    int total_amount)
{


    AudioMixer* mixer =
        static_cast<AudioMixer*>(userdata);



    int muestras =
        additional_amount /
        sizeof(float) /
        2;


    if (muestras > 512)
        muestras = 512;



    std::vector<float> buffer(
        muestras * 2);



    for (int i = 0;i < muestras;i++)
    {


        float carro1 =
            mixer->carro1->GenerateSample();



        float carro2 =
            mixer->carro2->GenerateSample();




        // IZQUIERDA

        buffer[i * 2] = carro1;



        // DERECHA

        buffer[i * 2 + 1] = carro2;


    }



    SDL_PutAudioStreamData(
        stream,
        buffer.data(),
        buffer.size() * sizeof(float));

}




bool AudioMixer::Init(
    EngineSound* motor1,
    EngineSound* motor2)
{


    carro1 = motor1;

    carro2 = motor2;




    SDL_AudioSpec salida{};


    salida.freq = 48000;

    salida.format = SDL_AUDIO_F32;

    salida.channels = 2;


    device =
        SDL_OpenAudioDevice(
            SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
            nullptr);



    if (device == 0)
    {

        std::cout
            << "Error audio "
            << SDL_GetError()
            << std::endl;


        return false;

    }

    SDL_AudioSpec formato{};

    formato.freq = 48000;
    formato.format = SDL_AUDIO_F32;
    formato.channels = 2;


    stream =
        SDL_CreateAudioStream(
            &formato,
            &formato);


    SDL_SetAudioStreamGetCallback(
        stream,
        AudioCallback,
        this);



    SDL_BindAudioStream(
        device,
        stream);

    SDL_FlushAudioStream(
        stream);



    SDL_ResumeAudioDevice(
        device);



    return true;

}




void AudioMixer::Close()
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