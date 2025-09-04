#include "android_utils.h"

AAssetManager* AndroidUtils::asset_manager_ = nullptr;
std::string AndroidUtils::data_dir_;

AAssetManager* AndroidUtils::get_asset_manager_from_java(JNIEnv* env, jobject activity) {
    jclass activity_class = env->GetObjectClass(activity);
    jmethodID activity_class_getAssets = env->GetMethodID(activity_class, "getAppAssets", "()Landroid/content/res/AssetManager;");
    if (activity_class_getAssets == nullptr) {
        return nullptr;
    }

    jobject asset_manager = env->CallObjectMethod(activity, activity_class_getAssets); // activity.getAssets();
    jobject global_asset_manager = env->NewGlobalRef(asset_manager);
    asset_manager_ = AAssetManager_fromJava(env, global_asset_manager);
    return asset_manager_;
}

std::string AndroidUtils::get_data_dir_from_java(JNIEnv* env, jobject activity) {
    jclass activity_class = env->GetObjectClass(activity);
    jmethodID meth = env->GetMethodID(activity_class, "getAppStorage", "()Ljava/lang/String;");
    if (meth == nullptr) {
        return nullptr;
    }

    jobject s = env->CallObjectMethod(activity, meth); // activity.getAssets();

    data_dir_ = get_string(env,(jstring)s);
    return data_dir_;
}

std::string AndroidUtils::get_string(JNIEnv* env, jstring s) {
    const char *str = env->GetStringUTFChars(s, nullptr);
    std::string p(str);
    env->ReleaseStringUTFChars(s, str);
    return p;
}