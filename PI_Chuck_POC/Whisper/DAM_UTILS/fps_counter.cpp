//
// Created by damca on 07/12/2023.
//

#include "fps_counter.h"
#include "logging.h"
#include <sys/time.h>

std::map<std::string, long> FpsCounter::map_;
std::string FpsCounter::last_tag_;

long FpsCounter::timestampMs() {
    timeval t;
    gettimeofday(&t, nullptr);
    long secs = t.tv_sec - 1689000000L;
    long mSecs = t.tv_usec / 1000;
    return secs * 1000 + mSecs;
}

bool FpsCounter::update_timestamp() {
    if (first_time_ == 0)
        first_time_ = timestampMs();
    number_of_frames_++;
    //take frame rate after 10 secs
    long now = timestampMs();
    if (now - first_time_ >= ((long) 10 * 1000)) {
        frame_rate_ = (float)number_of_frames_ / 10.0;
        first_time_ = now;
        number_of_frames_ = 0;
        return true;
    }
    return false;
}

void FpsCounter::stopwatchStart(){
    stopwatchStart_ = timestampMs();
}
long FpsCounter::stopwatchStop(){
    return timestampMs() - stopwatchStart_;
}

void FpsCounter::t_start(const std::string& tag){
    map_[tag] = timestampMs();
    last_tag_ = tag;
}

void FpsCounter::t_stop(const std::string& tag, const std::string& message) {
    std::string t = tag;

    if (t.empty()){
        t = last_tag_;
    }
    if (map_.count(t) > 0) {
        LOG(INFO) << "TIMING: " << timestampMs() - map_[t] << " : " << t << " : " << message;
    }
}
