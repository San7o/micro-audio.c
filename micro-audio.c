// SPDX-License-Identifier: MIT
//
// micro-audio.c
// =============
//
// A tiny C99 wrapper over miniaudio for managing audio sounds and
// streams.
//
// Author:  Giovanni Santini
// Mail:    giovanni.santini@proton.me
// License: MIT
//
//
// API
// ---
//
//    int audio_initialize(Audio *a);
//    int audio_terminate(Audio *a);
//
//    int audio_init_stream(Audio *a, const char* stream_name);
//    int audio_load(Audio *a, const char* audio_name,
//                   const char* audio_path, const char* stream_name);
//    int audio_play(Audio *a, const char* audio_name);
//
//    int audio_stream_start(Audio *a, const char* stream_name);
//    int audio_stream_stop(Audio *a, const char* stream_name);
//    int audio_stream_set_volume(Audio *a, const char* stream_name,
//                                float volume);
//

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

//
// Errors
//

#define AUDIO_SUCCESS                0
#define AUDIO_ERROR_ENGINE_INIT     -1
#define AUDIO_ERROR_STREAM_INIT     -2
#define AUDIO_ERROR_UNKNOWN_STREAM  -3
#define AUDIO_ERROR_INIT_SOUND      -4
#define AUDIO_ERROR_UNKNOWN_SOUND   -5
#define AUDIO_ERROR_STARTING_STREAM -6
#define AUDIO_ERROR_STOPPING_STREAM -7

//
// Types
//

typedef ma_sound_group audio_stream_t;
typedef ma_sound audio_sound_t;

typedef struct audio_stream_ll audio_stream_ll;
struct audio_stream_ll {
  audio_stream_ll *next;
  const char* name;
  audio_stream_t stream;
};

typedef struct audio_sound_ll audio_sound_ll;
struct audio_sound_ll {
  audio_sound_ll *next;
  const char* name;
  audio_sound_t sound;
};

typedef struct {
  ma_engine engine;
  audio_stream_ll *streams;
  audio_sound_ll *sounds;
} Audio;

//
// API
//

int audio_initialize(Audio *a);
int audio_terminate(Audio *a);

int audio_init_stream(Audio *a, const char* stream_name);
int audio_load(Audio *a, const char* audio_name,
               const char* audio_path, const char* stream_name);
int audio_play(Audio *a, const char* audio_name);

// Stream control
int audio_stream_start(Audio *a, const char* stream_name);
int audio_stream_stop(Audio *a, const char* stream_name);
int audio_stream_set_volume(Audio *a, const char* stream_name,
                            float volume);

audio_stream_ll *audio_stream_ll_get(Audio *a, const char* stream_name);

//
// Implementation
//

int audio_initialize(Audio *a)
{
  assert(a);
  ma_result result;

  a->sounds = NULL;
  a->streams = NULL;
  
  result = ma_engine_init(NULL, &a->engine);
  if (result != MA_SUCCESS)
    return AUDIO_ERROR_ENGINE_INIT;
  
  return AUDIO_SUCCESS;
}

int audio_terminate(Audio *a)
{
  if (!a) return true;
  
  // Uninitialize sounds
  {
    audio_sound_ll *it = a->sounds;
    audio_sound_ll *prev = NULL;
    while(it)
    {
      ma_sound_uninit(&it->sound);
      prev = it;
      it = it->next;
      free(prev);
    }
  }

  // Uninitialize streams
  {
    audio_stream_ll *it = a->streams;
    audio_stream_ll *prev = NULL;
    while(it)
    {
      ma_sound_group_uninit(&it->stream);
      prev = it;
      it = it->next;
      free(prev);
    }
  }
  
  ma_engine_uninit(&a->engine);
  
  return AUDIO_SUCCESS;
}

int audio_init_stream(Audio *a, const char* stream_name)
{
  assert(a);
  assert(stream_name);
  audio_stream_ll *stream = malloc(sizeof(audio_stream_ll));
  assert(stream);

  stream->name = stream_name;
  stream->next = NULL;


  // Initialize stream
  if (ma_sound_group_init(&a->engine, 0, NULL, &stream->stream)
      != MA_SUCCESS)
  {
    free(stream);
    return AUDIO_ERROR_STREAM_INIT;
  }

  // Register stream in Audio
  if (!a->streams)
  {
    a->streams = stream;
  } else
  {
    audio_stream_ll *it = a->streams;
    while(true)
    {
      if (!it->next)
      {
        it->next = stream;
        break;
      }
      it = it->next;
    }
  }
  return AUDIO_SUCCESS;
}

int audio_load(Audio *a, const char* audio_name,
               const char* audio_path, const char* stream_name)
{
  assert(a);
  assert(audio_path);
  assert(stream_name);

  // Look for stream with [stream_name]
  audio_stream_ll *stream = audio_stream_ll_get(a, stream_name);
  if (!stream)
    return AUDIO_ERROR_UNKNOWN_STREAM;
  
  audio_sound_ll *sound = malloc(sizeof(audio_sound_ll));
  assert(sound);
  sound->name = audio_name;
  sound->next = NULL;

  // Initialize sound
  if (ma_sound_init_from_file(&a->engine, audio_path, 0, &stream->stream, NULL, &sound->sound) != MA_SUCCESS)
  {
    free(sound);
    return AUDIO_ERROR_INIT_SOUND;
  }

  // Register sound in Audio
  if (!a->sounds)
  {
    a->sounds = sound;
  } else
  {
    audio_sound_ll *it = a->sounds;
    while(true)
    {
      if (!it->next)
      {
        it->next = sound;
        break;
      }
      it = it->next;
    }
  }
  return AUDIO_SUCCESS;
}

int audio_play(Audio *a, const char* audio_name)
{
  assert(a);

  audio_sound_ll *sound = a->sounds;
  while(sound)
  {
    if (strcmp(sound->name, audio_name) == 0)
      break;

    sound = sound->next;
  }
  if (!sound)
    return AUDIO_ERROR_UNKNOWN_SOUND;
  
  ma_sound_start(&sound->sound);
  return AUDIO_SUCCESS;
}

int audio_stream_start(Audio *a, const char* stream_name)
{
  assert(a);
  assert(stream_name);

  audio_stream_ll *stream = audio_stream_ll_get(a, stream_name);
  if (!stream)
    return AUDIO_ERROR_UNKNOWN_STREAM;

  if (ma_sound_group_start(&stream->stream) != MA_SUCCESS)
    return AUDIO_ERROR_STARTING_STREAM;
  
  return AUDIO_SUCCESS;
}

int audio_stream_stop(Audio *a, const char* stream_name)
{
  assert(a);
  assert(stream_name);

  audio_stream_ll *stream = audio_stream_ll_get(a, stream_name);
  if (!stream)
    return AUDIO_ERROR_UNKNOWN_STREAM;

  if (ma_sound_group_stop(&stream->stream) != MA_SUCCESS)
    return AUDIO_ERROR_STOPPING_STREAM;
  
  return AUDIO_SUCCESS;
}

int audio_stream_set_volume(Audio *a, const char* stream_name,
                            float volume)
{
  assert(a);
  assert(stream_name);

  audio_stream_ll *stream = audio_stream_ll_get(a, stream_name);
  if (!stream)
    return AUDIO_ERROR_UNKNOWN_STREAM;

  ma_sound_group_set_volume(&stream->stream, volume);
  return AUDIO_SUCCESS;
}

audio_stream_ll *audio_stream_ll_get(Audio *a, const char* stream_name)
{
  assert(a);
  assert(stream_name);

  audio_stream_ll *stream = a->streams;
  while (stream)
  {
    if (strcmp(stream_name, stream->name) == 0)
      break;
    stream = stream->next;
  }

  return stream;
}

// Example

int main(void)
{
  int ret;
  Audio a = {0};
  ret = audio_initialize(&a);
  assert(ret == AUDIO_SUCCESS);

  ret = audio_init_stream(&a, "default");
  assert(ret == AUDIO_SUCCESS);

  ret = audio_load(&a, "sample", "sample.mp3", "default");
  assert(ret == AUDIO_SUCCESS);

  ret = audio_play(&a, "sample");
  assert(ret == AUDIO_SUCCESS);

  sleep(2);

  ret = audio_stream_stop(&a, "default");
  assert(ret == AUDIO_SUCCESS);

  sleep(1);

  ret = audio_stream_set_volume(&a, "default", 0.3);
  assert(ret == AUDIO_SUCCESS);
  
  ret = audio_stream_start(&a, "default");
  assert(ret == AUDIO_SUCCESS);
  
  sleep(3);
  
  ret = audio_terminate(&a);
  assert(ret == AUDIO_SUCCESS);
  
  return 0;
}
