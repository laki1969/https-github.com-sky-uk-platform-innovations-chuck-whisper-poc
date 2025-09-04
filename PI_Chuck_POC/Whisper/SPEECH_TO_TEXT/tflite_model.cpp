#include "tflite_model.h"

#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>

#include <tensorflow/lite/model.h>
#include <tensorflow/lite/optional_debug_tools.h>

#include <tensorflow/lite/interpreter.h>
#include <tensorflow/lite/kernels/register.h>
#include <tensorflow/lite/model.h>
#include <tensorflow/lite/tools/gen_op_registration.h>
#include "tensorflow/lite/context_util.h"

#include <tensorflow/lite/delegates/serialization.h>
#include <tensorflow/lite/delegates/gpu/delegate_options.h>
#include <tensorflow/lite/delegates/gpu/delegate.h>

#include "logging.h"

using namespace std;

extern string APP_PATH;

TfLiteModel::TfLiteModel(MODEL_SIZE aSize, MODEL_TYPE aType, MODEL_CHIP aChip, const std::string& aLan)
: delegate__(tflite::Interpreter::TfLiteDelegatePtr(nullptr, nullptr))
{
    std::stringstream fn;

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

    fn << APP_PATH << "/models/whisper_" << m << "-whisper" << d << ".tflite";

    IF_LOGGING << "Loading model: " << fn.str();
    std::string fns = fn.str();
    model_ =
            tflite::FlatBufferModel::BuildFromFile(fns.c_str());


    if (model_ == nullptr) {
        LOG(ERROR) << "Can't find: " << fns.c_str();
    }

    CHECK(model_ != nullptr);

    tflite::InterpreterBuilder builder(*model_, resolver_);
    builder(&interpreter_);
    CHECK(interpreter_ != nullptr);

    if (aChip == NPU)
        applyNpuDelegate();
    else if (aChip == GPU)
        applyGpuDelegate();

    CHECK(interpreter_->AllocateTensors() == kTfLiteOk);
}

TfLiteModel::~TfLiteModel() {
    TfLiteGpuDelegateV2Delete(delegate_);
}

bool TfLiteModel::applyGpuDelegate() {
    std::string model_token = tflite::delegates::StrFingerprint(model_->GetModel()->buffers()->data(),
                                                                model_->GetModel()->buffers()->size());
    IF_LOGGING << "StrFingerprint generated token : " << model_token << std::endl;

    auto localOptions = TfLiteGpuDelegateOptionsV2Default();
    localOptions.inference_preference = TFLITE_GPU_INFERENCE_PREFERENCE_SUSTAINED_SPEED;//TFLITE_GPU_INFERENCE_PREFERENCE_BALANCED;
    localOptions.inference_priority1 = TFLITE_GPU_INFERENCE_PRIORITY_MIN_LATENCY;
    localOptions.inference_priority2 = TFLITE_GPU_INFERENCE_PRIORITY_AUTO;
    localOptions.inference_priority3 = TFLITE_GPU_INFERENCE_PRIORITY_AUTO;
    // localOptions.experimental_flags = TFLITE_GPU_EXPERIMENTAL_FLAGS_CL_ONLY;// | TFLITE_GPU_EXPERIMENTAL_FLAGS_ENABLE_SERIALIZATION ;
    // localOptions.experimental_flags = TFLITE_GPU_EXPERIMENTAL_FLAGS_ENABLE_SERIALIZATION;
    //localOptions.serialization_dir = serialiseUrl.c_str();
    localOptions.model_token = model_token.c_str();
#define RUN_MODELS_ON_GPU
#ifdef RUN_MODELS_ON_GPU
    delegate_ = TfLiteGpuDelegateV2Create(&localOptions);
    interpreter_->ModifyGraphWithDelegate(delegate_);
#endif
    return true;
}

bool TfLiteModel::applyNpuDelegate() {
    delegate_options_ = TfLiteQnnDelegateOptionsDefault();
    delegate_options_.backend_type = kHtpBackend;
    delegate_options_.htp_options.precision = kHtpFp16;
    delegate_options_.htp_options.performance_mode = kHtpHighPerformance;
    //delegate_options_.log_level = kLogLevelDebug;
    // delegate_options_.htp_options.optimization_strategy = kHtpOptimizeForPrepare;
/*
    fp32_node_ids_vec_.push_back(0);
    fp32_node_ids_vec_.push_back(1);
    fp32_node_ids_vec_.push_back(217);
    fp32_node_ids_vec_.push_back(314);
    fp32_node_ids_vec_.push_back(500);
    fp32_node_ids_vec_.push_back(687);
    fp32_node_ids_vec_.push_back(874);
    fp32_node_ids_vec_.push_back(1061);
    fp32_node_ids_vec_.push_back(1248);
    fp32_node_ids_vec_.push_back(1435);
    fp32_node_ids_vec_.push_back(1622);
    fp32_node_ids_vec_.push_back(1809);
    fp32_node_ids_vec_.push_back(1996);
    fp32_node_ids_vec_.push_back(2183);
    fp32_node_ids_vec_.push_back(2370);
    fp32_node_ids_vec_.push_back(2559);

    delegate_options_.skip_options.skip_delegate_node_ids =
            fp32_node_ids_vec_.data();
    delegate_options_.skip_options.skip_delegate_node_ids_nr =
            fp32_node_ids_vec_.size();
            */

    TfLiteDelegate* delegate_ptr = TfLiteQnnDelegateCreate(&delegate_options_);


    TfLiteStatus rval = interpreter_->ModifyGraphWithDelegate(delegate_ptr);
    CHECK(rval == kTfLiteOk);
    return true;
}

bool TfLiteModel::TfLiteGetFP32NodeIds() {

    std::unordered_set<TfLiteType> floating_point_types{
            kTfLiteUInt8};//, kTfLiteFloat32, kTfLiteFloat64};

    const std::vector<int> execution_plan = interpreter_->execution_plan();
    for (const int& node_index : execution_plan) {
        const std::pair<TfLiteNode, TfLiteRegistration>* node_and_reg_pair =
                interpreter_->node_and_registration(node_index);
        size_t floating_point_tensor_number = 0;
        // Float type are support op, skip
        if (IsHtpQuantizedSupportFloatDataTypeOp(
                node_and_reg_pair->second.builtin_code)) {
            continue;
        }

        auto x = node_and_reg_pair->first.inputs;
        for (const auto& input_tensor_index :
                tflite::TfLiteIntArrayView(node_and_reg_pair->first.inputs)) {
            const TfLiteTensor* input_tensor =
                    interpreter_->tensor(input_tensor_index);
            if (input_tensor != NULL) {
            floating_point_tensor_number +=
                    floating_point_types.count(input_tensor->type);
            }
        }
        for (const auto& output_tensor_index :
                tflite::TfLiteIntArrayView(node_and_reg_pair->first.outputs)) {
            const TfLiteTensor* output_tensor =
                    interpreter_->tensor(output_tensor_index);

            floating_point_tensor_number +=
                    floating_point_types.count(output_tensor->type);
        }
        if (floating_point_tensor_number > 0) {
            fp32_node_ids_vec_.emplace_back(node_index);
        }
    }

    std::cout << "There are " << fp32_node_ids_vec_.size()
              << " floating point input or output in the " << model_file_name_
              << std::endl;
    std::cout << "Skip Node List: ";
    for (int i = 0; i < fp32_node_ids_vec_.size(); i++) {
        std::cout << fp32_node_ids_vec_[i] << ", ";
    }
    std::cout << std::endl;

    return true;
}


