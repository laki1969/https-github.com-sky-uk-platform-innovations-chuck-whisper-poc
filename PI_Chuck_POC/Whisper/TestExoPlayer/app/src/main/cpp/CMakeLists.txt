# For more information about using CMake with Android Studio, read the
# documentation: https://d.android.com/studio/projects/add-native-code.html.
# For more examples on how to use CMake, see https://github.com/android/ndk-samples.

# Sets the minimum CMake version required for this project.
cmake_minimum_required(VERSION 3.22.1)

# Declares the project name. The project name can be accessed via ${ PROJECT_NAME},
# Since this is the top level CMakeLists.txt, the project name is also accessible
# with ${CMAKE_PROJECT_NAME} (both CMake variables are in-sync within the top level
# build script scope).
project("myapplication")



# Creates and names a library, sets it as either STATIC
# or SHARED, and provides the relative paths to its source code.
# You can define multiple libraries, and CMake builds them for you.
# Gradle automatically packages shared libraries with your APK.
#
# In this top level CMakeLists.txt, ${CMAKE_PROJECT_NAME} is used to define
# the target library name; in the sub-module's CMakeLists.txt, ${PROJECT_NAME}
# is preferred for the same purpose.
#
# In order to load a library into your app from Java/Kotlin, you must call
# System.loadLibrary() and pass the name of the library defined here;
# for GameActivity/NativeActivity derived applications, the same library name must be
# used in the AndroidManifest.xml file.

#set(CPP_SRC "C:/Users/DCH49/Sky_GitHub/PI_Chuck_POC/Whisper/CPP")
#set(CPP_SRC_2 "C:/Users/DCH49/Sky_GitHub/PI_Chuck_POC/Whisper/VS_Qualcomm_Whisper/QualcommWhisperTest")
set(SPEECH_TO_TEXT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../SPEECH_TO_TEXT")
set(DAM_UTILS "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../DAM_UTILS")

set(DEPENDENCIES "C:/Users/DCH49/Sky_GitHub/PI_Chuck_POC/Whisper/Dependencies")
set(TFLITE_LIB_PATH "C:/Users/DCH49/Sky_GitHub/PI_Chuck_POC/Whisper/Dependencies/TfLite/libs/android")
set(QNN_LIBS_PATH "H:/Frameworks/QualcommNeuralProcessing/v2.29.0.241129/qairt/2.29.0.241129/lib/aarch64-android")
set(QNN_LIBS_HEX_PATH "H:/Frameworks/QualcommNeuralProcessing/v2.29.0.241129/qairt/2.29.0.241129/lib/hexagon-v73/unsigned")
SET(QNN_HEADERS "H:/Frameworks/QualcommNeuralProcessing/qairt/2.31.0.250130/include/QNN")

message(DEPENDENCIES="${DEPENDENCIES}")

add_definitions(

        -DTIMINGS
        -DWHISPER_LANG_EN

        -DWHISPER_BASE
        #-DWHISPER_SMALL

        #-DENC_TFLITE
        -DENC_QNN

        #-DDEC_TFLITE
        -DDEC_QNN

        #-DENCODER_CHIP_CPU
        #-DENCODER_CHIP_GPU
        -DENCODER_CHIP_NPU

        -DDECODER_CHIP_CPU
        #-DDECODER_CHIP_GPU
        #-DDECODER_CHIP_NPU

        #-DTRANSCRIBE_IN_AUDIO_THREAD

        #-DCACHE_ENCODER_OUTPUT_TENSORS
        #-DCACHE_ENCODER_INPUT_TENSOR
        #-DREAD_CACHED_ENCODER_OUTPUT_TENSORS
        #-DACTUALLY_WRITE_THE_CACHES

        # shovel audio data through the models AFAP without playing it
        #-DFORCE_AUDIO

        # delay playing audio a few secs for synchro
        -DDELAYING_TACTIC
)

add_library(${CMAKE_PROJECT_NAME} SHARED
        native-lib.cpp

        ${SPEECH_TO_TEXT}/qnn_model.cpp
        ${SPEECH_TO_TEXT}/transcribe_audio.cpp
        ${SPEECH_TO_TEXT}/decoder_model.cpp
        ${SPEECH_TO_TEXT}/encoder_model.cpp
        ${SPEECH_TO_TEXT}/detokenizer.cpp
        ${SPEECH_TO_TEXT}/mel_spectrogram.cpp
        ${SPEECH_TO_TEXT}/whisper_model_QC.cpp
        ${SPEECH_TO_TEXT}/whisper_app.cpp

        ${SPEECH_TO_TEXT}/qnn/QnnInstance.cpp
        ${SPEECH_TO_TEXT}/qnn/WrapperUtils/QnnWrapperUtils.cpp
        ${SPEECH_TO_TEXT}/qnn/Log/LogUtils.cpp
        ${SPEECH_TO_TEXT}/qnn/Log/Logger.cpp
        ${SPEECH_TO_TEXT}/qnn/QnnTensorUtils.cpp
        ${SPEECH_TO_TEXT}/qnn/DataUtil.cpp

        ${DAM_UTILS}/logging.cc
        ${DAM_UTILS}/fps_counter.cpp
        ${DAM_UTILS}/test_utils.cpp
        ${DAM_UTILS}/numpty.cpp
        ${DAM_UTILS}/test_utils.cpp
        ${DAM_UTILS}/android_utils.cpp
)

include_directories(
        .
        ${DAM_UTILS}
        ${SPEECH_TO_TEXT}
        #${CPP_SRC}
        #${CPP_SRC_2}
        #${DEPENDENCIES}/NumCpp/include
        #${DEPENDENCIES}/TfLite/headers
        #"H:/Frameworks/QualcommNeuralProcessing/qairt/2.31.0.250130/include/QNN/TFLiteDelegate"
        "H:/Frameworks/oboe-1.9.3/prefab/modules/oboe/include"
        ${QNN_HEADERS}
)
# Specifies libraries CMake should link to your target library. You
# can link libraries from various origins, such as libraries defined in this
# build script, prebuilt third-party libraries, or Android system libraries.
target_link_libraries(${CMAKE_PROJECT_NAME}
        # List libraries link to the target library
        android
        log
        H:/Frameworks/oboe-1.9.3/prefab/modules/oboe/libs/android.arm64-v8a/liboboe.so
        ${TFLITE_LIB_PATH}/libtensorflowlite.so
        ${TFLITE_LIB_PATH}/libtensorflowlite_flex.so
        ${TFLITE_LIB_PATH}/libtensorflowlite_gpu_delegate.so
        H:/Frameworks/QualcommNeuralProcessing/qairt/2.31.0.250130/lib/aarch64-android/libQnnTFLiteDelegate.so
        H:/Frameworks/QualcommNeuralProcessing/qairt/2.31.0.250130/lib/aarch64-android/libQnnHtpV73Stub.so
        # C:/Users/DCH49/AppData/Local/Android/Sdk/ndk/21.1.6352462/sources/cxx-stl/llvm-libc++/libs/arm64-v8a/libc++_shared.so
        # C:/Users/DCH49/Sky_GitHub/libOpenCL.so
        # C:/Users/DCH49/Sky_GitHub/libcutils.so
        # C:/Users/DCH49/Sky_GitHub/libvndksupport.so
        # C:/Users/DCH49/Sky_GitHub/libc++.so
        # C:/Users/DCH49/Sky_GitHub/libbase.so
        # C:/Users/DCH49/Sky_GitHub/libdl_android.so
        # C:/Users/DCH49/Sky_GitHub/ld-android.so
)
