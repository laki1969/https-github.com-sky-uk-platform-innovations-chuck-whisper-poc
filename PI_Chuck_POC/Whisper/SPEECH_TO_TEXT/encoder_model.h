#pragma once
#include "model_type.h"

#include <string>
#include "numpty.h"

#include ENC_MODEL_CLASS_H

class EncoderModel : public ENC_MODEL_CLASS
{
public:
	EncoderModel(MODEL_SIZE aSize, MODEL_CHIP aChip, const std::string& aLan = "en");
	virtual ~EncoderModel();
};

