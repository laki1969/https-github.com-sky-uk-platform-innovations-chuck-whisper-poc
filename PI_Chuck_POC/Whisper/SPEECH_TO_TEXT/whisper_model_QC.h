#pragma once

#include "encoder_model.h"
#include "decoder_model.h"

#include "dam_defs.h"

class WhisperModelQC
{
public:
	WhisperModelQC(MODEL_SIZE aSize, MODEL_CHIP aEncChip, MODEL_CHIP aDecChip, const std::string& aLan = "en");
    ~WhisperModelQC();

	void encoder(const  SPECTROGRAM& aMels, K_CACHE& aKCache, V_CACHE& aVCache);

	void decoder(
		const FINAL_TOKENS& aTokens,
		const INDEX& aIndex,
		const K_CACHE& aKCache_cross,
		const V_CACHE& aVCache_cross,
		K_CACHE& aKCache_self,
		V_CACHE& aVCache_self,
		LOGITS& aLogits
	);

	int n_audio_state_ = 768;
	int n_text_layer_ = 12;
	int n_text_ctx_ = 448;

	EncoderModel* encoder_;

	DecoderModel* decoder_;

    void flush_in();
    void flush_out();
private:


    bool reading_cached(const SPECTROGRAM& aMels);
    void encoder_cache_op(K_CACHE& aKCache, V_CACHE& aVCache);
    std::string cache_name(const std::string& aBase);
    int counter_ = 0;

	//std::string model_name_;
};

