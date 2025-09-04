#include "whisper_model_QC.h"
#ifdef COMMENT
audio
name : audio
tensor : float32[1, 80, 3000]
identifier : 0
k_cache
name : k_cache
tensor : float32[12, 12, 64, 1500]
identifier : 1524
v_cache
name : v_cache
tensor : float32[12, 12, 1500, 64]
identifier : 1486








name : x
tensor : int32[1, 1]
identifier : 0
index
name : index
tensor : int32[1, 1]
identifier : 1
k_cache_cross
name : k_cache_cross
tensor : float32[12, 12, 64, 1500]
identifier : 2
v_cache_cross
name : v_cache_cross
tensor : float32[12, 12, 1500, 64]
identifier : 3
k_cache_self
name : k_cache_self
tensor : float32[12, 12, 64, 224]
identifier : 4
v_cache_self
name : v_cache_self
tensor : float32[12, 12, 224, 64]
identifier : 5
#endif
#include <vector>

#include "test_utils.h"
#include "android_utils.h"

//#define CACHE_ENCODER_OUTPUT_TENSORS
//#define CACHE_ENCODER_INPUT_TENSOR
//#define ACTUALLY_WRITE_THE_CACHES

WhisperModelQC::WhisperModelQC(MODEL_SIZE aSize, MODEL_CHIP aEncChip, MODEL_CHIP aDecChip, const std::string& aLan)
    {
    encoder_ = new EncoderModel(aSize, aEncChip, aLan);
    decoder_ = new DecoderModel(aSize, aDecChip, aLan);
}

WhisperModelQC::~WhisperModelQC() {
    delete encoder_;
    delete decoder_;
}

extern std::string TEST_TENSOR_PATH;

void WhisperModelQC::encoder(const SPECTROGRAM& aMels, K_CACHE& aKCache, V_CACHE& aVCache) {
	encoder_->clear_tensors();

    //temp to check spec with float16
   // std::vector<float> temp;
   // temp.resize(aMels.size());
   // for (int i = 0; i < aMels.size(); i++)
   //     temp[i] = (float)aMels[i];

	assert(encoder_->present_ip_tensor<SPECTROGRAM_TYPE>(aMels, { 1,80,3000 }, 0));

    if (!reading_cached(aMels)) {
        encoder_->run();
        encoder_->copy_op_tensor<KV_CACHE_TYPE>(aKCache, 0);
        encoder_->copy_op_tensor<KV_CACHE_TYPE>(aVCache, 1);
    }
    encoder_cache_op(aKCache, aVCache);

    counter_++;
}

bool WhisperModelQC::reading_cached(const SPECTROGRAM& aMels) {
#ifdef CACHE_ENCODER_INPUT_TENSOR
#ifdef ACTUALLY_WRITE_THE_CACHES
    std::vector<SPECTROGRAM_TYPE> ffs;//aMels is const
    ffs.resize(aMels.size());
    memcpy(ffs.data(), aMels.data(), aMels.size() * sizeof(SPECTROGRAM_TYPE));
    AndroidUtils::dump_to_data_dir(cache_name("good/in0"), ffs);
#endif
#endif
#ifdef READ_CACHED_ENCODER_OUTPUT_TENSORS
    return true; //=don't run the model
#endif
    return false;
    }

void WhisperModelQC::encoder_cache_op(K_CACHE& aKCache, V_CACHE& aVCache) {
#ifdef READ_CACHED_ENCODER_OUTPUT_TENSORS
    std::vector<float> v = TestUtils::getVectorFromFile<float>(cache_name("out0"));
    aKCache.resize(v.size());
    memcpy(aKCache.data(), v.data(), v.size() * sizeof(float));

    v = TestUtils::getVectorFromFile<float>(cache_name("out1"));
    aVCache.resize(v.size());
    memcpy(aVCache.data(), v.data(), v.size() * sizeof(float));

    aKCache.set_shape(encoder_->get_output_shape(0));
    aVCache.set_shape(encoder_->get_output_shape(1));
#endif

#ifdef CACHE_ENCODER_OUTPUT_TENSORS
#ifdef ACTUALLY_WRITE_THE_CACHES
    AndroidUtils::dump_to_data_dir(cache_name("good/out0"), aKCache);
    AndroidUtils::dump_to_data_dir(cache_name("good/out1"), aVCache);
#endif
#endif
}

std::string WhisperModelQC::cache_name(const std::string& aBase) {
    return aBase + "_" + std::to_string(counter_);;
}

void WhisperModelQC::decoder(const FINAL_TOKENS& aTokens,
    const INDEX& aIndex,
    const K_CACHE& aKCache_cross,
    const V_CACHE& aVCache_cross,
    K_CACHE& aKCache_self,
    V_CACHE& aVCache_self,
    LOGITS& aLogits
    ) {

    decoder_->clear_tensors();

    vector<TOKENS_TYPE> v;
    for (auto l: aTokens)
        for (auto t: l)
            v.push_back(t);

    NumptyShape tokens_shape;
    tokens_shape.push_back((int) aTokens.size());
    tokens_shape.push_back((int) aTokens[0].size());

    decoder_->present_ip_tensor<TOKENS_TYPE>(v, tokens_shape, 0);
    decoder_->present_ip_tensor<INDEX_TYPE>(aIndex, aIndex.shape, 1);
    decoder_->present_ip_tensor<KV_CACHE_TYPE>(aKCache_cross, aKCache_cross.shape, 2);
    decoder_->present_ip_tensor<KV_CACHE_TYPE>(aVCache_cross, aVCache_cross.shape, 3);
    decoder_->present_ip_tensor<KV_CACHE_TYPE>(aKCache_self, aKCache_self.shape, 4);
    decoder_->present_ip_tensor<KV_CACHE_TYPE>(aVCache_self, aVCache_self.shape, 5);

    decoder_->run();

    decoder_->copy_op_tensor<LOGITS_TYPE>(aLogits, 0);
    decoder_->copy_op_tensor<KV_CACHE_TYPE>(aKCache_self, 1);
    decoder_->copy_op_tensor<KV_CACHE_TYPE>(aVCache_self, 2);
}

void WhisperModelQC::flush_in() {
    std::vector<SPECTROGRAM_TYPE> f;
    f.resize(1*80*3000);
    encoder_->present_ip_tensor<SPECTROGRAM_TYPE>(f, {}, 0);
}
