#pragma once

#include <vector>
#include <map>
#include "numpty.h"

#include "model_type.h"

#define STRING_LIST Numpty<std::string>


#ifdef ONNX
#define TOKENS_TYPE int64_t
#else
#define TOKENS_TYPE int
#endif

#define TOKENS_LIST Numpty<TOKENS_TYPE>
//#define TOKENS_LIST std::list<TOKENS_TYPE>
#define FINAL_TOKENS Numpty<TOKENS_LIST>
#define TOKENS_INF std::numeric_limits<TOKENS_TYPE>::infinity()

#define TOKENS_LIST_TUPLE std::tuple<TOKENS_LIST, TOKENS_TYPE>
#define TOKENS_LOWEST std::numeric_limits<TOKENS_TYPE>::lowest()

#define SPECTROGRAM_TYPE ENC_FLOAT_TYPE
typedef std::vector<SPECTROGRAM_TYPE> SPECTROGRAM;

#define AUDIO_FEATURES_TYPE float
#define AUDIO_FEATURES Numpty<AUDIO_FEATURES_TYPE>

#define LOGITS_TYPE DEC_FLOAT_TYPE
#define LOGITS Numpty<LOGITS_TYPE>
#define LOGITS_LIST Numpty<LOGITS>
#define LOGITS_INF std::numeric_limits<float>::infinity()
#define LOGITS_LOWEST std::numeric_limits<LOGITS_TYPE>::lowest()
#define LOGITS_NAN std::numeric_limits<LOGITS_TYPE>::quiet_NaN()

#define KV_CACHE_TYPE DEC_FLOAT_TYPE
#define KV_CACHE Numpty<KV_CACHE_TYPE>

#define TOKENS_SCORE_MAP std::map<TOKENS_LIST, LOGITS_TYPE>
#define TOKENS_IDX_MAP std::map<TOKENS_LIST, int>
#define SEQUENCES std::vector<TOKENS_SCORE_MAP>

#define K_CACHE Numpty<KV_CACHE_TYPE>
#define V_CACHE Numpty<KV_CACHE_TYPE>
#define INDEX_TYPE int
#define INDEX Numpty<INDEX_TYPE>





