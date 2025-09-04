#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

#include "qnn_model.h"
#include "logging.h"

#include "android_utils.h"

using namespace std;

extern string APP_PATH;
//whisper_base_en-whisperdecoder-snapdragon_8_gen_2
QnnModel::QnnModel(MODEL_SIZE aSize, MODEL_TYPE aType, MODEL_CHIP aChip, const std::string& aLan) {

    std::string m;
    if (aSize == MODEL_SIZE::BASE)
        m = "base_";
    else if (aSize == MODEL_SIZE::SMALL)
        m = "small_";

    m += aLan;

    std::string d;
    if (aType == MODEL_TYPE::ENCODER)
        d = "encoder";
    else if (aType == MODEL_TYPE::DECODER)
        d = "decoder";

    std::string fn = "whisper_" + m + "-whisper" + d + "-snapdragon_8_gen_2.bin";

    mQnn = new QnnInstance();
    mQnn->loadQNNmodel(fn, qnn_tensor_utils::InputDataType::FLOAT);
}

QnnModel::~QnnModel() {
    delete mQnn;
}


