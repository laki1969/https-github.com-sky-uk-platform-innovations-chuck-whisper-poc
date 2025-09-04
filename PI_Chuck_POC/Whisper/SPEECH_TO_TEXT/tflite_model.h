#pragma once
#include <string>

#include <tensorflow/lite/interpreter.h>
#include <tensorflow/lite/model.h>
#include <tensorflow/lite/kernels/register.h>

#include "dam_defs.h"

#include "QnnTFLiteDelegate.h"
#include "tensorflow/lite/builtin_ops.h"

#include "numpty.h"

using namespace std;


class TfLiteModel {
public:

   //TfLiteModel(): delegate__(tflite::Interpreter::TfLiteDelegatePtr(nullptr, nullptr){}

    TfLiteModel(MODEL_SIZE aSize, MODEL_TYPE aType, MODEL_CHIP aChip = CPU, const std::string& aLan = "en");

    bool TfLiteGetFP32NodeIds();
    //virtual void Run(TensorBase* aFrame) = 0;

    virtual ~TfLiteModel();

protected:
    std::unique_ptr<tflite::FlatBufferModel> model_;
    //tflite::ops::builtin::BuiltinOpResolver resolver_;
    tflite::ops::builtin::BuiltinOpResolverWithoutDefaultDelegates resolver_;
    std::unique_ptr<tflite::Interpreter> interpreter_;
    TfLiteDelegate* delegate_;

    //
public:
    virtual bool run() {
        interpreter_->Invoke();
        return true;
    }

    virtual void clear_tensors() { }

    //  "base class" stuff :-)
    template<class T>
    bool present_ip_tensor(const vector<T>& aSrc, const vector<int>& aShape, int aTensorIndex){
        TfLiteTensor* input_tensor = interpreter_->tensor(interpreter_->inputs()[aTensorIndex]);
        memcpy((void*)input_tensor->data.f, (void*)aSrc.data(), aSrc.size() * sizeof(T));
        return true;
    }

    template<class T>
    bool copy_op_tensor(Numpty<T>& aDst, int aTensorIndex) {
        TfLiteTensor* output_tensor = interpreter_->tensor(interpreter_->outputs()[aTensorIndex]);
        aDst.resize(output_tensor->bytes / sizeof(T));
        memcpy(aDst.data(), output_tensor->data.f, output_tensor->bytes);
        aDst.set_shape(get_output_shape(aTensorIndex));
        return true;
    }

    void push_input_shape(std::vector<int> aShape) {input_shapes_.push_back(aShape);}
    void push_output_shape(std::vector<int> aShape) {output_shapes_.push_back(aShape);}

    std::vector<int> get_input_shape(int aIndex) {
        return input_shapes_[aIndex];
    }

    std::vector<int> get_output_shape(int aIndex) {
        return output_shapes_[aIndex];
    }

private:
    std::vector<std::vector<int>> input_shapes_;
    std::vector<std::vector<int>> output_shapes_;

private:
    bool applyNpuDelegate();
    bool applyGpuDelegate();

    std::string model_file_name_{"mix_precision_sample.tflite"};
    //std::unique_ptr<tflite::Interpreter> interpreter_;
    tflite::Interpreter::TfLiteDelegatePtr delegate__;
    std::vector<int> fp32_node_ids_vec_;
    TfLiteQnnDelegateOptions delegate_options_;

    const std::unordered_set<std::int32_t> htp_quantized_support_float_datatype_op{
            kTfLiteBuiltinCast,       kTfLiteBuiltinReshape, kTfLiteBuiltinTranspose,
            kTfLiteBuiltinDequantize, kTfLiteBuiltinPow,     kTfLiteBuiltinQuantize};

    bool IsHtpQuantizedSupportFloatDataTypeOp(const std::int32_t& op_type) {
        return htp_quantized_support_float_datatype_op.count(op_type) > 0;
    }
};

