#pragma once

// Compat declarations for the small subset of SDL_mixer API used by the project.
// If SDL_mixer headers are available these will be redundant; the guards
// ensure we don't redefine macros that already exist.

#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

struct Mix_Chunk; // forward

#ifndef MIX_INIT_WAV
#define MIX_INIT_WAV 0x00000001
#endif

int Mix_Init(int flags);
int Mix_OpenAudio(int freq, unsigned short format, int channels, int chunksize);
const char* Mix_GetError(void);
void Mix_CloseAudio(void);
void Mix_Quit(void);
Mix_Chunk* Mix_LoadWAV(const char* file);
int Mix_PlayChannel(int channel, Mix_Chunk* chunk, int loops);
void Mix_FreeChunk(Mix_Chunk* chunk);

#ifdef __cplusplus
}
#endif
