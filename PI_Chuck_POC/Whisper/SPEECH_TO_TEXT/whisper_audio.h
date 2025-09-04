#pragma once

#include "dam_defs.h"


class WhisperAudio
{
public:
	void log_mel_spectrogram(const char* aFile);
	void get_segment(SPECTROGRAM& aSegment, int aIndex);

	static const int SAMPLE_RATE = 16000;
	static const int N_MELS = 80;
	static const int HOP_LENGTH = 160;
	static const int CHUNK_LENGTH = 30;
	static const int N_SAMPLES = CHUNK_LENGTH * SAMPLE_RATE;
	static const int N_FRAMES = N_SAMPLES / HOP_LENGTH;

	SPECTROGRAM mel_vector_;
private:
	float seg_factor_;
};

