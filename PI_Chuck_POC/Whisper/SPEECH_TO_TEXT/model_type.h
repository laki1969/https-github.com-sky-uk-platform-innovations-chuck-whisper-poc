#pragma once

typedef enum MODEL_CHIP {CPU, GPU, NPU} MODEL_CHIP;
typedef enum MODEL_TYPE {ENCODER, DECODER} MODEL_TYPE;
typedef enum MODEL_SIZE {TINY, BASE, SMALL, LARGE} MODEL_SIZE;

#ifdef ENC_ONNX
#define ENC_FLOAT_TYPE float
#define ENC_MODEL_CLASS OnnxModel
#define ENC_MODEL_CLASS_H "OnnxModel.h"
#endif
#ifdef DEC_ONNX
#define DEC_FLOAT_TYPE float
#define DEC_MODEL_CLASS OnnxModel
#define DEC_MODEL_CLASS_H "OnnxModel.h"
#endif

#ifdef ENC_QNN
#define ENC_FLOAT_TYPE _Float16
#define ENC_MODEL_CLASS QnnModel
#define ENC_MODEL_CLASS_H "qnn_model.h"
#endif
#ifdef DEC_QNN
#define DEC_FLOAT_TYPE _Float16
#define DEC_MODEL_CLASS QnnModel
#define DEC_MODEL_CLASS_H "qnn_model.h"
#endif

#ifdef ENC_TFLITE
#define ENC_FLOAT_TYPE float
#define ENC_MODEL_CLASS TfLiteModel
#define ENC_MODEL_CLASS_H "tflite_model.h"
#endif
#ifdef DEC_TFLITE
#define DEC_FLOAT_TYPE float
#define DEC_MODEL_CLASS TfLiteModel
#define DEC_MODEL_CLASS_H "tflite_model.h"
#endif

