#include "whisper_audio.h"
#include "test_utils.h"
//carmack_1min_float.pcm
void WhisperAudio::log_mel_spectrogram(const char* aFile) {
	mel_vector_ = TestUtils::getVectorFromFile<float>(aFile);
	seg_factor_ = ((float)mel_vector_.size()) / ((float)N_MELS * N_FRAMES);
}

void WhisperAudio::get_segment(SPECTROGRAM& aSegment, int aIndex) {
	
	aSegment.resize(N_MELS * N_FRAMES);
	for (int i = 0; i < N_MELS; i++) {
		float index = ((float)N_FRAMES) * seg_factor_ * i;
		index += aIndex * (N_FRAMES);

		int indexI = index;
		memcpy(aSegment.data() + i * N_FRAMES, mel_vector_.data() + indexI, N_FRAMES * sizeof(float));
	}
}