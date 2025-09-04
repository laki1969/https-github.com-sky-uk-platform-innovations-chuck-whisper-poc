#pragma once

#include <android/asset_manager_jni.h>
#include <vector>
#include <string>
#include <test_utils.h>

class AndroidUtils {
public:
    static AAssetManager* asset_manager() { return asset_manager_;};
    static std::string data_dir() {return data_dir_;}
    static std::string get_data_dir_from_java(JNIEnv* env, jobject activity);
    static AAssetManager* get_asset_manager_from_java(JNIEnv* env, jobject activity);
    static std::string get_string(JNIEnv* env, jstring s);

    template<class T>
    static bool load_from_assets(const std::string& aName, std::vector<T>& aVec, AAssetManager* am = nullptr) {
        if (am == nullptr)
            am = asset_manager_;

        AAsset* asset = AAssetManager_open(am, aName.c_str(), AASSET_MODE_STREAMING);
        if (asset != nullptr) {
            long size = AAsset_getLength(asset);
            if (size > 0) {
                aVec.resize(size / sizeof(T));
                void* dst = (void*)aVec.data();
                AAsset_read(asset, dst, size);
            }
            AAsset_close(asset);
            return true;
        }
        return false;
    }

    template<class T>
    static bool load_from_data_dir(const std::string& aName, std::vector<T>& aVec) {
        TestUtils::getVectorFromFile<T>(data_dir_ + "/" + aName, aVec);
        return true;
    }

    template<class T>
    static void dump_to_data_dir(const std::string& aName, std::vector<T>& aVec) {
        std::string n = data_dir_ + "/" + aName;
        TestUtils::dumpT<T>(n, aVec.data(), aVec.size());
    }

    static AAssetManager* asset_manager_;
    static std::string data_dir_;
};