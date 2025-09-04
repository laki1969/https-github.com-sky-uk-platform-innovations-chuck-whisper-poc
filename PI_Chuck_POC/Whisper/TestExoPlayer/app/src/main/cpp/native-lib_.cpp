#include <jni.h>
#include <string>

extern "C" JNIEXPORT jstring JNICALL
Java_com_sky_pi_1chuck_1poc_myapplication_MainActivity_stringFromJNI(
        JNIEnv* env,
        jobject /* this */) {
    std::string hello = "Hello from C++";
    return env->NewStringUTF(hello.c_str());
}