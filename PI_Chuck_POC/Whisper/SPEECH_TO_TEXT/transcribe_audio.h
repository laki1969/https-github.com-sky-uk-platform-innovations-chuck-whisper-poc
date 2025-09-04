//
// Created by DCH49 on 06/03/2025.
//

#ifndef HELLOCHUCK_TRANSCRIBEAUDIO_H
#define HELLOCHUCK_TRANSCRIBEAUDIO_H
#include <vector>
#include "encoder_model.h"
#include "decoder_model.h"
#include "test_utils.h"
#include "whisper_app.h"
#include "mel_spectrogram.h"
#include <oboe/Oboe.h>
#include <semaphore.h>
#include <jni.h>

typedef enum PlayStatus {STOPPED, PLAYING, PAUSED, RECORDING} PlayStatus;

typedef enum TranscribeStatus {LOADING_WHISPER, WHISPER_LOADED, BUFFERING, BUFFERING_COMPLETE} TranscribeStatus;

class TranscribeAudio : public oboe::AudioStreamDataCallback {
public:
    ~TranscribeAudio();
    void init(sem_t* aTranscribeSem, sem_t* aStatusSem);
    int setVideo(const std::string& aVideoName);
    void start(int aDelayInSecs = 4);
    void start_mic(int aBufferSizeSecs = 4);
    void stop();
    void pause();
    void flush();

    PlayStatus state() {return playStatus_;}

    std::string transcribe_single_chunk();

    void send_to_android(JNIEnv* env, jobject caller);
    void send_status_to_android(JNIEnv* env, jobject caller);

    oboe::DataCallbackResult onAudioReady(oboe::AudioStream *audioStream, void *audioData, int32_t numFrames);
    oboe::DataCallbackResult onMicAudioReady(oboe::AudioStream *audioStream,
                                                              void *audioData, int32_t numFrames);
    const int srate = 16000;

    std::string get_text() {
        return text_;
    }

    void clear_text() {
        text_.clear();
    }

private:
    void create_segments();

    void update_status(TranscribeStatus aStatus);

    int seconds_of_audio(int aSec) { return aSec * srate; }
    PlayStatus playStatus_;

    void init_audio_out();
    void init_audio_mic();
    void init_model();

    void copyPcm(void* aDst, int aDestOffest, void* aSrc, int aSrcOffset, int aLen);

    std::shared_ptr<oboe::AudioStream> stream_;
    oboe::AudioStreamBuilder* builder_;
    std::vector<float> pcm_;
    int samples_played_;

    std::vector<std::vector<float>> segments_;
    int current_segment_ = 0;
    int current_segment_size_ = 0;
    int segment_to_transcribe_ = 0;

    WhisperApp* app_ = nullptr;
    WhisperModelQC* model_ = nullptr;
    Detokenizer* tokenizer_ = nullptr;
    MelSpectrogram* spectrogram_ = nullptr;

    sem_t* transcribe_sem_ = nullptr;
    sem_t* status_sem_ = nullptr;

    std::string text_; //to send to android

    std::vector<float> delay_buffer_;
    int delay_buffer_initial_size_;
    bool played_initial_delay_ = false;

    int samples_played_since_started_;

    TranscribeStatus transcribe_status_;

    int delayInSecs_;
    bool local_file_mode_ = false;
    void doTheWholeFileWithTimestamps();
    void doTheWholeFileWithTimestamps2();
    int local_file_mode_pos_;

    bool mic_ = false;


};


#endif //HELLOCHUCK_TRANSCRIBEAUDIO_H
