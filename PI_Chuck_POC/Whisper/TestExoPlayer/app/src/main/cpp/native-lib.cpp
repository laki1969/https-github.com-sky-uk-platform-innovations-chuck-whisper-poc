#include <jni.h>
#include <string>
#include <thread>
#include <semaphore.h>

#include "logging.h"
#include "detokenizer.h"

#include "transcribe_audio.h"
#include "fps_counter.h"
#include "android_utils.h"

#ifdef __is_identifier // Compatibility with non-clang compilers.
#if !__is_identifier(_Float16)
typedef _Float16 f16;
    #define FLOAT16_BUILTIN
#endif
#endif

TranscribeAudio s;
sem_t transcribe_sem_;
sem_t status_sem_;

extern "C" JNIEXPORT int JNICALL
Java_com_sky_pi_1chuck_1poc_myapplication_MainActivity_setVideo(JNIEnv* env,jobject o, jstring videoName) {
    std::string v = AndroidUtils::get_string(env, videoName);
    return s.setVideo(v);

}

extern "C" JNIEXPORT void JNICALL
Java_com_sky_pi_1chuck_1poc_myapplication_MainActivity_start(JNIEnv* env,
        jobject o, int delayInSecs) {

    s.start(delayInSecs);
}

extern "C" JNIEXPORT void JNICALL
Java_com_sky_pi_1chuck_1poc_myapplication_MainActivity_stop(JNIEnv* env,jobject o) {

    s.stop();
}

extern "C" JNIEXPORT void JNICALL
Java_com_sky_pi_1chuck_1poc_myapplication_MainActivity_pause(JNIEnv* env,
                                                          jobject o) {
    s.pause();
}

extern "C" JNIEXPORT void JNICALL
Java_com_sky_pi_1chuck_1poc_myapplication_MainActivity_listenForStatusUpdates(JNIEnv* env,
       jobject o) {

    do {
        sem_wait(&status_sem_);
        s.send_status_to_android(env, o);
    } while (true);
}


extern "C" JNIEXPORT void JNICALL
Java_com_sky_pi_1chuck_1poc_myapplication_MainActivity_listenForTranscription(JNIEnv* env,
            jobject o) {


    do {
        sem_wait(&transcribe_sem_);

        if (s.state() == PLAYING) {

            T_START("Transcribe");
            std::string t = s.transcribe_single_chunk();
            T_STOP;
        }

        if (s.state() == PLAYING)
            s.send_to_android(env, o);
    } while(true);
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_sky_pi_1chuck_1poc_myapplication_MainActivity_stringFromJNI(
        JNIEnv* env,
        jobject o /* this */) {
    std::string hello = "";

    MessageLogger::create_android_log_file("com.sky.pi_chuck_poc.myapplication");
    LOG(INFO) << "Boo";

    AndroidUtils::get_asset_manager_from_java(env, o);
    AndroidUtils::get_data_dir_from_java(env, o);

    sem_init(&transcribe_sem_, 0, 0);
    sem_init(&status_sem_, 0, 0);
    s.init(&transcribe_sem_, &status_sem_);

    return env->NewStringUTF(hello.c_str());
}

extern "C" JNIEXPORT void JNICALL
Java_com_sky_pi_1chuck_1poc_myapplication_MainActivity_startMic(
        JNIEnv* env,
        jobject o , int bufferSizeSecs) {
    s.start_mic(bufferSizeSecs);
}