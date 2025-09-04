#include "encoder_model.h"
#include "test_utils.h"

EncoderModel::EncoderModel(MODEL_SIZE aSize, MODEL_CHIP aChip, const std::string& aLan)
: ENC_MODEL_CLASS(aSize, MODEL_TYPE::ENCODER, aChip, aLan) {
#ifdef WHISPER_BASE
    push_input_shape({ 1, 80, 3000 });
    push_output_shape({6,8,64,1500});
    push_output_shape({6,8,1500,64});
    //push_output_shape({6,8,64,224});
    //push_output_shape({6,8,224,64});

#elif WHISPER_SMALL
	push_input_shape({ 1, 80, 3000 });
    push_output_shape({12,12,64,1500});
    push_output_shape({12,12,64,64});
#endif
}

EncoderModel::~EncoderModel() {

}


