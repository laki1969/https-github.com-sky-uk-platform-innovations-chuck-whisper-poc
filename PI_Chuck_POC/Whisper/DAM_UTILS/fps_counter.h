//
// Created by damca on 07/12/2023.
//

#ifndef TESTSENSE2BETA_FPSCOUNTER_H
#define TESTSENSE2BETA_FPSCOUNTER_H

#include <string>
#include <map>

class FpsCounter {
public:
    bool update_timestamp();
    float get_frame_rate(){return frame_rate_;}
    void stopwatchStart();
    long stopwatchStop();

    static void t_start(const std::string& tag);
    static void t_stop(const std::string& tag="", const std::string& message="");
    static long timestampMs();

private:
    int number_of_frames_ = 0;
    float frame_rate_ = 0;
    long first_time_ = 0;
    long stopwatchStart_;

    static std::map<std::string, long> map_;
    static std::string last_tag_;
};

#ifdef TIMINGS
#define T_START(x) FpsCounter::t_start(x);
#define T_STOP FpsCounter::t_stop();
#define T_STOP1(x) FpsCounter::t_stop(x);
#define T_STOP2(x, y) FpsCounter::t_stop(x, y);
#else
#define T_START(x)
#define T_STOP
#define T_STOP1(x)
#define T_STOP2(x, y)
#endif

#endif //TESTSENSE2BETA_FPSCOUNTER_H
