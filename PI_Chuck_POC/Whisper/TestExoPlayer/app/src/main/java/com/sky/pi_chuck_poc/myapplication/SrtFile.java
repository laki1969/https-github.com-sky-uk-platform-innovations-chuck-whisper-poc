package com.sky.pi_chuck_poc.myapplication;

import java.util.ArrayList;

public class SrtFile {

    private Boolean mComplete = false;
    private ArrayList<String> mSubs;
    private ArrayList<Float> mStartTimes;
    private ArrayList<Float> mEndTimes;

    public SrtFile() {
        clear();
    }

    void add(String sub, float s, float e) {
        mSubs.add(sub);
        mStartTimes.add(s);
        mEndTimes.add(e);
    }

    void setComplete(Boolean tf) {
        mComplete = tf;
    }

    Boolean isComplete() {
        return mComplete;
    }
    Boolean complete() {
        return mComplete;
    }

    public int count() {
        return mSubs.size();
    }

    public void clear() {
        mSubs = new ArrayList<String>();
        mStartTimes = new ArrayList<Float>();
        mEndTimes = new ArrayList<Float>();
    }

    String getSub(int i) {
        if (count() > i) {
            return mSubs.get(i);
        }
        return "";
    }

    public float getStartTime(int i) {
        if (count() > i) {
            return mStartTimes.get(i);
        }
        return -1;
    }

    public float getEndTime(int i) {
        if (count() > i) {
            return mEndTimes.get(i);
        }
        return -1;
    }

    long getStartTimeMs(int i) {
        return ms(getStartTime(i));
    }

    long getEndTimeMs(int i) {
        return ms(getEndTime(i));
    }

    long ms(float v) {
        v *= 1000;
        return (long)v;
    }

    int searchForSub(long ts) {
        for (int i = 0; i < count() - 1; i++) {
            if (ts > getStartTimeMs(i) && ts < getStartTimeMs(i + 1)) {
                return i;
            }
        }
        return -1;
    }
}
