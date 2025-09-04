#include "decoder_model.h"

DecoderModel::DecoderModel(MODEL_SIZE aSize, MODEL_CHIP aChip, const std::string& aLan)
: DEC_MODEL_CLASS(aSize, MODEL_TYPE::DECODER, aChip, aLan) {
#ifdef WHISPER_BASE
    push_input_shape({1,1});//int32
    push_input_shape({1,1});//int32
    push_input_shape({6,8,64,1500});//f32
    push_input_shape({6,8,1500,64});//f32
    push_input_shape({6,8,64,224});//f32
    push_input_shape({6,8,224,64});//f32

    push_output_shape({1, 1, 51864});
    push_output_shape({6,8,64,224});
    push_output_shape({6,8,224,64});

#elif WHISPER_SMALL
    push_input_shape({1,1});//int32
    push_input_shape({1,1});//int32
    push_input_shape({12,12,64,150});//f32
    push_input_shape({12,12,1500,64});//f32
    push_input_shape({12,12,64,224});//f32
    push_input_shape({12,12,224,64});//f32

    push_output_shape({1, 1, 51864});
    push_output_shape({12, 12, 64, 224});
    push_output_shape({12, 12, 224, 64});
#endif

}

DecoderModel::~DecoderModel() {

}
