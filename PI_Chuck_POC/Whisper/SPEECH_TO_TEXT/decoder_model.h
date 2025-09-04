#pragma once
#include "model_type.h"

#include "numpty.h"

#include DEC_MODEL_CLASS_H

class DecoderModel : public DEC_MODEL_CLASS
{
public:
	enum {TOKENS_TENSOR, AUDIO_FEATURES_TENSOR, KV_CACHE_TENSOR, OFFSET_TENSOR};
	DecoderModel(MODEL_SIZE aSize, MODEL_CHIP aChip, const std::string& aLan = "en");
	virtual ~DecoderModel();
};


