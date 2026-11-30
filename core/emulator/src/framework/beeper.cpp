// ***************************************************************************************
// ***************************************************************************************
//
//		Name:		beeper.cpp
//		Purpose:	SoundSupport library for SDL3.
//		Created:	12th February 2024.
//		Author:		qxxxb (https://github.com/qxxxb/sdl2-beeper)
//					Paul Robson (paul@robsons.org.uk)
//
// ***************************************************************************************
// ***************************************************************************************

#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <ctype.h>
#include "gfx.h"
#include <queue>
#include <cmath>
#include "sys_processor.h"
#include <hardware.h>
#include <common.h>


#define SAMPLE_RATE 	(44100)

static SDL_AudioStream *m_audioStream = NULL;

// ***************************************************************************************
//
//		Callback when the audio device wants more data. SDL3 converts from the format
//		asked for (signed 16 bit mono) to whatever the device uses, so only that one
//		format has to be produced here.
//
// ***************************************************************************************

static void audioCallback(void* userdata,SDL_AudioStream *stream,int additional,int total) {
	(void)userdata;(void)total;
	int16_t buffer[512];
	int samples = additional / (int)sizeof(int16_t);								// Samples wanted.
	while (samples > 0) {
		int count = (samples < 512) ? samples : 512;
		for (int i = 0;i < count;i++) {
			buffer[i] = (int16_t)(SNDGetNextSample() / 128.0 * INT16_MAX);
		}
		SDL_PutAudioStreamData(stream,buffer,count * (int)sizeof(int16_t));
		samples -= count;
	}
}

// ***************************************************************************************
//
//								Open a sound device
//
// ***************************************************************************************

void SOUNDOpen() {
	SDL_AudioSpec spec;
	SDL_zero(spec);
	spec.freq = SAMPLE_RATE;
	spec.format = SDL_AUDIO_S16;
	spec.channels = 1;
	//
	//		Small buffer : less delay before a beep is heard. It is only a hint.
	//
	SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES,"512");
	m_audioStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,audioCallback,NULL);
	if (m_audioStream == NULL) {
		SDL_Log("Failed to open audio: %s", SDL_GetError());
	}
}

// ***************************************************************************************
//
//								End the Sound system
//
// ***************************************************************************************

void SOUNDClose() {
	if (m_audioStream != NULL) SDL_DestroyAudioStream(m_audioStream);
	m_audioStream = NULL;
}

// ***************************************************************************************
//
//								Start playing sound
//
// ***************************************************************************************

void SOUNDPlay() {
	if (m_audioStream != NULL) SDL_ResumeAudioStreamDevice(m_audioStream);
}

// ***************************************************************************************
//
//								Stop playing sound
//
// ***************************************************************************************

void SOUNDStop() {
	if (m_audioStream != NULL) SDL_PauseAudioStreamDevice(m_audioStream);
}

// ***************************************************************************************
//
//      Function that returns the sample rate in Hz of the implementeing hardware
//
// ***************************************************************************************

int SNDGetSampleFrequency(void) {
    return SAMPLE_RATE;
}
