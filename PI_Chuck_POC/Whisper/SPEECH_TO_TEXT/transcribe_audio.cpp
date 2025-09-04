//
// Created by DCH49 on 06/03/2025.
//
#define NUM_SEGMENTS 16

#define SAMPLE_RATE 16000

#include "transcribe_audio.h"
#include "test_utils.h"

#include "test_utils.h"
#include <thread>
#include "numpty.h"

void TranscribeAudio::init(sem_t* aTranscribeSem, sem_t* aStatusSem) {
    if (app_ == nullptr) {
        transcribe_sem_ = aTranscribeSem;
        status_sem_ = aStatusSem;

        update_status(LOADING_WHISPER);

        playStatus_ = STOPPED;

        init_model();

        tokenizer_ = new Detokenizer();
        tokenizer_->load_from_assets("vocab.json");

        app_ = new WhisperApp(*model_, *tokenizer_);

        spectrogram_ = new MelSpectrogram();

        update_status(WHISPER_LOADED);
    }
}

TranscribeAudio::~TranscribeAudio() {
    delete app_;
    delete model_;
    delete tokenizer_;
    delete transcribe_sem_;
    delete spectrogram_;
}

void TranscribeAudio::init_model() {
    MODEL_SIZE ms = MODEL_SIZE::BASE;
#ifdef WHISPER_SMALL
    ms = MODEL_SIZE::SMALL;
#endif

    MODEL_CHIP enc_chip = MODEL_CHIP::CPU;
#ifdef ENCODER_CHIP_GPU
    enc_chip = MODEL_CHIP::GPU;
#elif ENCODER_CHIP_NPU
    enc_chip = MODEL_CHIP::NPU;
#endif

    MODEL_CHIP dec_chip = MODEL_CHIP::CPU;
#ifdef DECODER_CHIP_GPU
    dec_chip = MODEL_CHIP::GPU;
#elif DECODER_CHIP_NPU
    dec_chip = MODEL_CHIP::NPU;
#endif

    std::string lan="";
#ifdef WHISPER_LANG_EN
    lan = "en";
#endif

    model_ = new WhisperModelQC(ms, enc_chip, dec_chip, lan);
}

void TranscribeAudio::init_audio_out() {
    mic_ = false;
    builder_ = new oboe::AudioStreamBuilder();
    builder_->setDirection(oboe::Direction::Output);
    //builder_->setPerformanceMode(oboe::PerformanceMode::LowLatency);
    builder_->setSharingMode(oboe::SharingMode::Exclusive);
    builder_->setFormat(oboe::AudioFormat::Float);
    builder_->setChannelCount(oboe::ChannelCount::Mono);
    builder_->setSampleRate(SAMPLE_RATE);
    builder_->setDataCallback(this);
    builder_->setFramesPerDataCallback(16000);
    oboe::Result result = builder_->openStream(stream_);
}

int TranscribeAudio::setVideo(const std::string& aVideoName) {
    AndroidUtils::load_from_data_dir("videos/" + aVideoName + ".snd", pcm_);
    int durationMs = pcm_.size() / 16;
    int s30 = seconds_of_audio(30);
    int s = pcm_.size();
    int r = s % s30;
    if (r != 0) {
        s += (s30 - r);
        pcm_.resize(s);
    }
    return durationMs;
}

void TranscribeAudio::create_segments() {
    flush();
    std::vector<float> s;
    s.resize(SAMPLE_RATE * 40);
    for (int i = 0; i < NUM_SEGMENTS; i++)
        segments_.push_back(s);
}

void TranscribeAudio::start(int aDelayInSecs) {
   // doTheWholeFileWithTimestamps2();

    local_file_mode_ = aDelayInSecs == 30;
    if (local_file_mode_) {
        aDelayInSecs = 8;
        local_file_mode_pos_ = 0;
    }

    init_audio_out();
    delayInSecs_ = aDelayInSecs;

    if (playStatus_ == STOPPED) {
        update_status(BUFFERING);

        create_segments();

        delay_buffer_initial_size_ = aDelayInSecs * SAMPLE_RATE;
        delay_buffer_.resize(delay_buffer_initial_size_);
        played_initial_delay_ = false;

        samples_played_since_started_ = 0;

    }

    stream_->requestStart();
    playStatus_ = PLAYING;
}

void TranscribeAudio::doTheWholeFileWithTimestamps() {
    playStatus_ = PLAYING;


    SPECTROGRAM mels;
    int s30 = seconds_of_audio(30);
  // local_file_mode_pos_  = s30;

            int samples_to_process = s30;
    int left = pcm_.size() - local_file_mode_pos_;
    if (left > 1000) {
        if (left < s30) {
            samples_to_process = left;
        }
        std::string text;
        const float* ptr = pcm_.data() + local_file_mode_pos_;
        MelSpectrogram sp;
       sp.to_spectrogram(ptr, 0, s30, mels);
        text = app_->transcribe_single_chunk(mels);
        app_->Split30sIntoTimestampedLinesFromLastTokens(local_file_mode_pos_ / srate);
        text_ = text;//timestamped, the whole 30s

        text_ = app_->get_timestamps_for_java();

        local_file_mode_pos_ += s30;
    } else {
        text_ = "<subs done>";//urrgh
    }
}

void TranscribeAudio::flush() {
    samples_played_ = 0;
    current_segment_ = 0;
    current_segment_size_ = 0;
    segments_.clear();
    delay_buffer_.clear();
    text_.clear();
}

void TranscribeAudio::stop(){
    if (playStatus_ != STOPPED) {
    stream_->requestStop();
    stream_->requestFlush();
    playStatus_ = STOPPED;
    delete builder_;
    stream_.reset();
    flush();
    }
}

void TranscribeAudio::pause() {
    stream_->requestPause();
    playStatus_ = PAUSED;
}

void TranscribeAudio::update_status(TranscribeStatus aStatus) {
    transcribe_status_ = aStatus;
    sem_post(status_sem_);
}

oboe::DataCallbackResult TranscribeAudio::onAudioReady(oboe::AudioStream *audioStream, void *audioData, int32_t numFrames) {

    if (mic_) {
        return onMicAudioReady(audioStream, audioData, numFrames);
    }

   if (playStatus_ != PLAYING)
       return oboe::DataCallbackResult::Continue;

    if (local_file_mode_) {
        sem_post(transcribe_sem_);
        return oboe::DataCallbackResult::Continue;
    }

    samples_played_since_started_ += numFrames;

    if (!played_initial_delay_) {
        if (samples_played_since_started_ > delay_buffer_initial_size_) {
            played_initial_delay_ = true;
            update_status(BUFFERING_COMPLETE);
        }
    }

    int chunkSize = seconds_of_audio(delayInSecs_);
#ifndef DELAYING_TACTIC
#ifdef PLAY_SOUND_FROM_CPP
    copyPcm(audioData, 0, pcm_.data(), samples_played_, numFrames);
#endif
#else
#ifdef PLAY_SOUND_FROM_CPP
    copyPcm(audioData, 0, delay_buffer_.data(), 0, numFrames);
#endif
    Numpty<float>::erase_first_elements(delay_buffer_, numFrames);
    int oldSize = delay_buffer_.size();
    delay_buffer_.resize(oldSize + numFrames);
    copyPcm(delay_buffer_.data(), oldSize,  pcm_.data(), samples_played_, numFrames);
#endif

    copyPcm(segments_[current_segment_].data(),
            current_segment_size_, pcm_.data(),
            samples_played_,
            numFrames);

    current_segment_size_ += numFrames;

    if (current_segment_size_ >= chunkSize) {
        int next_segment = current_segment_ + 1;
        if (next_segment == NUM_SEGMENTS)
            next_segment = 0;

        segments_[next_segment].clear();

        segment_to_transcribe_ = current_segment_;

        sem_post(transcribe_sem_);

        current_segment_ = next_segment;
        current_segment_size_ = 0;
    }

    samples_played_ += numFrames;
    return oboe::DataCallbackResult::Continue;
}

std::string TranscribeAudio::transcribe_single_chunk() {
    if (local_file_mode_) {
        doTheWholeFileWithTimestamps();
    } else {
        SPECTROGRAM mels;
        spectrogram_->to_spectrogram(segments_[segment_to_transcribe_],
                                     0, seconds_of_audio(30), mels);
        std::string text = app_->transcribe_single_chunk(mels);
        text_ = text;
    }
    return text_;
}

void TranscribeAudio::send_to_android(JNIEnv* env, jobject caller) {
    jstring jniString = env->NewStringUTF(text_.c_str());
    // Assuming you have a method in Java that takes a String parameter
    jclass javaClass = env->GetObjectClass(caller);
    jmethodID methodId = env->GetMethodID(javaClass, "stringFromWhisper", "(Ljava/lang/String;)V");
    env->CallVoidMethod(caller, methodId, jniString);
    env->DeleteLocalRef(jniString); // Clean up local reference
}

void TranscribeAudio::send_status_to_android(JNIEnv* env, jobject caller) {
    std::string n = std::to_string((int)transcribe_status_);
    jstring jniString = env->NewStringUTF(n.c_str());
    // Assuming you have a method in Java that takes a String parameter
    jclass javaClass = env->GetObjectClass(caller);
    jmethodID methodId = env->GetMethodID(javaClass, "statusFromWhisper", "(Ljava/lang/String;)V");
    env->CallVoidMethod(caller, methodId, jniString);
    env->DeleteLocalRef(jniString); // Clean up local reference
}

void TranscribeAudio::copyPcm(void* aDst, int aDestOffest, void* aSrc, int aSrcOffset, int aLen) {
    float* dst = (float*)aDst;
    dst += aDestOffest;

    float* src = (float*)aSrc;
    src += aSrcOffset;

    memcpy(dst, src, aLen * sizeof(float));
}

//---------------------------------------------------
//---------------------------------------------------
//---------------------------------------------------
//---------------------------------------------------
//---------------------------------------------------
//---------------------------------------------------

void TranscribeAudio::init_audio_mic() {
    mic_ = true;
    builder_ = new oboe::AudioStreamBuilder();
    builder_->setDeviceId(oboe::VoiceRecognition);
    builder_->setDirection(oboe::Direction::Input);
    builder_->setPerformanceMode(oboe::PerformanceMode::LowLatency);
    builder_->setPerformanceMode(oboe::PerformanceMode::None);
    builder_->setFormat(oboe::AudioFormat::Float);
    builder_->setChannelCount(oboe::ChannelCount::Mono);
    builder_->setInputPreset(oboe::InputPreset::Unprocessed);
    builder_->setSharingMode(oboe::SharingMode::Shared);
    builder_->setSampleRate(SAMPLE_RATE);
    builder_->setDataCallback(this);
    builder_->setFramesPerDataCallback(16000);
    oboe::Result result = builder_->openStream(stream_);
}

void TranscribeAudio::start_mic(int aBufferSizeSecs) {
    delayInSecs_ = aBufferSizeSecs;//whisper buffer size (eg 5)
    init_audio_mic();
    create_segments();
    stream_->requestStart();
    playStatus_ = RECORDING;
}

oboe::DataCallbackResult TranscribeAudio::onMicAudioReady(oboe::AudioStream *audioStream,
                                                          void *audioData, int32_t numFrames) {
    if (playStatus_ != RECORDING)
        return oboe::DataCallbackResult::Continue;

    int chunkSize = seconds_of_audio(delayInSecs_);

    copyPcm(segments_[current_segment_].data(),
            current_segment_size_, audioData,
            0,
            numFrames);

    current_segment_size_ += numFrames;

    if (current_segment_size_ >= chunkSize) {
        int next_segment = current_segment_ + 1;
        if (next_segment == NUM_SEGMENTS)
            next_segment = 0;

        segments_[next_segment].clear();

        segment_to_transcribe_ = current_segment_;

        sem_post(transcribe_sem_);

        current_segment_ = next_segment;
        current_segment_size_ = 0;
    }

    return oboe::DataCallbackResult::Continue;
}

void TranscribeAudio::doTheWholeFileWithTimestamps2() {

    playStatus_ = PLAYING;

    SPECTROGRAM mels;
    int s30 = seconds_of_audio(30);
    // local_file_mode_pos_  = s30;

    int offsetSecs = 0;
    int samples_to_process = s30;
    int size = pcm_.size();
    int processed = 0;

    while (processed < size) {
        const float* ptr = pcm_.data() + processed;
        MelSpectrogram sp;

        sp.to_spectrogram(ptr, 0, s30, mels);

      std::string text = app_->transcribe_single_chunk(mels);
        app_->Split30sIntoTimestampedLinesFromLastTokens(local_file_mode_pos_ / srate);
        //text_ = text;//timestamped, the whole 30s

        //text_ = app_->get_timestamps_for_java();

        processed += s30;
    }
}