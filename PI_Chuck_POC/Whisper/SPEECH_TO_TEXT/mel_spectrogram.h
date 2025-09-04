#pragma once

#include <vector>

#include <vector>

#include "test_utils.h"
#include "android_utils.h"

extern std::string APP_PATH;

class MelSpectrogram
{
public:
    MelSpectrogram();
    void to_spectrogram(const std::vector<float>& aPcm, int aStart, int aNumSamples, std::vector<SPECTROGRAM_TYPE>& aMels);
    void to_spectrogram(const float* aPcm, int aStart, int aNumSamples, std::vector<SPECTROGRAM_TYPE>& aMels);

    struct whisper_mel {
        whisper_mel(std::vector<SPECTROGRAM_TYPE>& aMels) : data(aMels) {}
        int n_len;
        int n_len_org;
        int n_mel;

        std::vector<SPECTROGRAM_TYPE>& data;
    };

    struct whisper_filters {
        void load() {
            if (AndroidUtils::asset_manager() != nullptr) {
                AndroidUtils::load_from_assets("mel_filters.bin", data);
            } else {
                AndroidUtils::load_from_data_dir("mel_filters.bin", data);
            }
            assert(data.size() == n_mel * n_fft);
        }
        int32_t n_mel = 80;
        int32_t n_fft = 201;

        std::vector<float> data;
    };

    bool log_mel_spectrogram(
        //DMC whisper_state& wstate,
        const float* samples,
        const int   n_samples,
        const int   /*sample_rate*/,
        const int   frame_size,
        const int   frame_step,
        const int   n_mel,
        const int   n_threads,
        const whisper_filters& filters,
        const bool   debug,
        whisper_mel& mel);

private:
    static void log_mel_spectrogram_worker_thread(int ith, const float* hann, const std::vector<float>& samples,
        int n_samples, int frame_size, int frame_step, int n_threads,
        const whisper_filters& filters, whisper_mel& mel);

    static void fft(float* in, int N, float* out);

    whisper_filters mel_filters_;
};

