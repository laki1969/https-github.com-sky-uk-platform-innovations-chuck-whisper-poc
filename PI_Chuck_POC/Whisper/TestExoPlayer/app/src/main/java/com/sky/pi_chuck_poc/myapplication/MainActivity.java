package com.sky.pi_chuck_poc.myapplication;

import static android.media.AudioManager.GET_DEVICES_INPUTS;
import static android.media.AudioManager.GET_DEVICES_OUTPUTS;

import androidx.annotation.Nullable;
import androidx.annotation.OptIn;
import androidx.appcompat.app.AppCompatActivity;
import androidx.media3.common.Format;
import androidx.media3.common.MediaItem;
import androidx.media3.common.Player;
import androidx.media3.common.util.UnstableApi;
import androidx.media3.datasource.DataSource;
import androidx.media3.datasource.DefaultHttpDataSource;
import androidx.media3.datasource.RawResourceDataSource;
import androidx.media3.exoplayer.ExoPlayer;
import androidx.media3.exoplayer.source.ProgressiveMediaSource;
import androidx.media3.exoplayer.video.VideoFrameMetadataListener;
import androidx.media3.ui.PlayerView;

import android.annotation.SuppressLint;
import android.app.ActionBar;
import android.content.Context;
import android.content.res.AssetManager;
import android.media.AudioManager;
import android.media.MediaFormat;
import android.net.Uri;
import android.os.Bundle;
import android.os.Handler;
import android.system.ErrnoException;
import android.system.Os;
import android.text.BoringLayout;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.widget.TextView;

import com.sky.pi_chuck_poc.myapplication.databinding.ActivityMainBinding;

import java.io.BufferedReader;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.util.ArrayList;
import java.util.Timer;
import java.util.TimerTask;



public class MainActivity extends AppCompatActivity {

    // Used to load the 'myapplication' library on application startup.
    static {
        System.loadLibrary("myapplication");
    }

    final int NUM_VIDS = 6;
    @SuppressLint("SdCardPath")
    String mAppPath = "/data/local/tmp/HelloChuck";

    final int DelayInSecs = 5;
    final int ProgressBarRateMs = 100;

    long seekJumpSecs = 10;

    private ActivityMainBinding binding;
    private Thread mWhisperThread;
    private Thread mStatusThread;


    //ArrayList<String> m30sSubs;
    //ArrayList<Float> m30sSubsStartTimes;
    int m30sSubsIndex;
    long mNextSubTitleTime;

    ArrayList<SrtFile> mSubs;

    private ArrayList<String> mVideos = new ArrayList<>();
    private int mVideoIndex;

    long mVideoPos = 0;
    long mVideoDuration = 0;


    ExoPlayer mPlayer;
    enum PlayStatus {STOPPED, PLAYING, PAUSED, PLAYING_LOCAL, PLAYING_LOCAL_WAITING_FOR_FIRST_SUBS, PLAYING_LOCAL_ALL_SUBS_RECEIVED};
    PlayStatus mPlayStatus = PlayStatus.STOPPED;

    Timer mTimer;
    TimerTask mTimerTask;
    Handler mHandler;
    int mProgressCount;
    Boolean mPlayLocal = false;

    @OptIn(markerClass = UnstableApi.class)
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        AudioManager am = (AudioManager)getSystemService(Context.AUDIO_SERVICE);
        android.media.AudioDeviceInfo[] d = am.getDevices(GET_DEVICES_INPUTS);

        try {
            Os.setenv("ADSP_LIBRARY_PATH", getApplicationInfo().nativeLibraryDir, true);
            Os.setenv("LD_LIBRARY_PATH", getApplicationInfo().nativeLibraryDir, true);
            Log.e("ADSP_LIBRARY_PATH", "set ADSP_LIBRARY_PATH " + getApplicationInfo().nativeLibraryDir);
        } catch (ErrnoException ex) {
            Log.e("Setup", "Cannot set ADSP_LIBRARY_PATH", ex);
            finish();
        }

        binding = ActivityMainBinding.inflate(getLayoutInflater());
        setContentView(binding.getRoot());

        onCreateChuck();
        try {
            readVideoNames();
        } catch (Exception e) {

        }

        setVideoToPlay(0);
      //  loadVideo();
        stopProgressBar();
        showSeekButtons(false, false);
        initSubs();

        setTitle("Chuck Real-Time On-Device Whisper Subtitles");
    }

    void startVideo() {
        mVideoPos = 0;
        mPlayer.play();
    }

    //------------------------------------------------------------------------------------------------------------------------------------------

    void doStop() {
        binding.startStop.setText("as stream");
        binding.startStopFile.setVisibility(View.VISIBLE);
        stop();// called from Exo cb
        reset30sSubs();
        enableVideoButtons(true);
        setSubtitle("");
        mPlayStatus = PlayStatus.STOPPED;
        mPlayer.stop();

        showSeekButtons(false, false);
        loadVideo();
    }

    void startVideoTimer(int delayInSecs) {
        Runnable delayedTask = new Runnable() {
            @Override
            public void run() {
                binding.startStop.setEnabled(true);
                startVideo();
            }
        };
        binding.getRoot().postDelayed(delayedTask, DelayInSecs * 1000);
    }

    void onCreateChuck() {
        try {
            Os.setenv("ADSP_LIBRARY_PATH", getApplicationInfo().nativeLibraryDir, true);
            Os.setenv("LD_LIBRARY_PATH", getApplicationInfo().nativeLibraryDir, true);
            Log.e("ADSP_LIBRARY_PATH", "set ADSP_LIBRARY_PATH " + getApplicationInfo().nativeLibraryDir);
        } catch (ErrnoException ex) {
            Log.e("Setup", "Cannot set ADSP_LIBRARY_PATH", ex);
            finish();
        }

        stringFromJNI();

        Runnable runnable2 = new Runnable() {
            public void run() {
                listenForStatusUpdates();
            }
        };

        mStatusThread = new Thread(runnable2);
        mStatusThread.start();

        startListeningForTranscriptions();
        /*
            binding.infoButton.setOnClickListener(new View.OnClickListener() {
                                                      public void onClick(View v) {
                                                          Boolean hidden = binding.infoButton.getVisibility() == View.GONE;
                                                          if (hidden) {
                                                              binding.infoButton.setVisibility(View.VISIBLE);
                                                              enableVideoButtons(false);
                                                          } else {
                                                              binding.infoButton.setVisibility(View.GONE);
                                                              enableVideoButtons(true);
                                                          }
                                                      }});

*/

            binding.startStopFile.setOnClickListener(new View.OnClickListener() {
                                             public void onClick(View v) {
                if (mPlayStatus == PlayStatus.STOPPED) {
                    showSeekButtons(false, false);
                    binding.startStop.setText("Stop");
                    binding.startStopFile.setVisibility(View.GONE);
                    mPlayLocal = true;

                    enableVideoButtons(false);

                    if (currentSubs().isComplete()) {
                        mPlayer.play();
                        mPlayStatus = PlayStatus.PLAYING_LOCAL_ALL_SUBS_RECEIVED;
                    } else {
                        currentSubs().clear();
                        binding.startStop.setEnabled(false);
                        start(30);
                        startVideoTimer(DelayInSecs);
                        startProgressBar();
                        mPlayStatus = PlayStatus.PLAYING_LOCAL_WAITING_FOR_FIRST_SUBS;
                    }
                }
            }
        });

        binding.startStop.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                if (mPlayStatus == PlayStatus.STOPPED) {
                    showSeekButtons(false, false);
                    binding.startStop.setText("Stop");
                    binding.startStop.setEnabled(false);
                    binding.startStopFile.setVisibility(View.GONE);

                    //setEnabled(binding.pause, true);

                    enableVideoButtons(false);
                    startVideoTimer(DelayInSecs);
                    mPlayStatus = PlayStatus.PLAYING;
                    binding.startStop.setEnabled(false);


                    start(DelayInSecs);
                    startProgressBar();
                } else  {
                   doStop();
                }
            }
        });


        /* NO PAUSE
        binding.pause.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                if (mPlayStatus == PlayStatus.PLAYING) {
                    binding.pause.setText("Resume");
                    pause();
                    mPlayStatus = PlayStatus.PAUSED;
                } else if (mPlayStatus == PlayStatus.PAUSED) {
                    binding.pause.setText("Pause");

                    start(mPlayLocal ? 30 : DelayInSecs);
                    mPlayStatus = PlayStatus.PLAYING;
                }
            }
        });

         */

        binding.video1.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
               setVideoToPlay(0);
            }
        });

        binding.video2.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                setVideoToPlay(1);
            }
        });

        binding.video3.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                setVideoToPlay(2);
            }
        });

        binding.video4.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                setVideoToPlay(3);
            }
        });

        binding.video5.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                setVideoToPlay(4);
            }
        });

        binding.video6.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                setVideoToPlay(5);
            }
        });

        binding.seekForward.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                long p = mPlayer.getCurrentPosition();
                mPlayer.seekTo(p + seekJumpSecs * 1000);
                mPlayer.play();
                searchFor30sSubtitle(p + seekJumpSecs * 1000);
                setSeekButtons();
            }
        });

        binding.seekBack.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                long p = mPlayer.getCurrentPosition();
                mPlayer.seekTo(p - seekJumpSecs * 1000);
                mPlayer.play();
                searchFor30sSubtitle(p - seekJumpSecs * 1000);
                setSeekButtons();
            }
        });
    }


    void setEnabled(View v, boolean tf) {

    }


    void stringFromWhisper(String s) {
        runOnUiThread(() -> {
            if (mPlayStatus == PlayStatus.PLAYING) {
                setSubtitle(s);
            } else if (mPlayStatus == PlayStatus.PLAYING_LOCAL_WAITING_FOR_FIRST_SUBS) {

                reset30sSubs();
                startVideo();
                mPlayStatus = PlayStatus.PLAYING_LOCAL;
            }
            if (mPlayStatus == PlayStatus.PLAYING_LOCAL) {
                process_30s_subs(s);
            }
        });
    }

    void reset30sSubs() {;
        m30sSubsIndex = 0;
        mNextSubTitleTime = 0;
    }

    void process_30s_subs(String s) {
        //ms,ms^text
        if (s.isEmpty()){
            setSeekButtons();
            return;
        }

        if (s.equals("<subs done>")) {
            if (mPlayStatus == PlayStatus.PLAYING_LOCAL) {
                mPlayStatus = PlayStatus.PLAYING_LOCAL_ALL_SUBS_RECEIVED;
                currentSubs().setComplete(true);
                setSeekButtons();
                return;
            }
        }

        //boolean first = m30sSubs.isEmpty();
        boolean first = currentSubs().count() == 0;

        String[] parts = s.split("\\^");

        if ((parts.length % 2) == 1) {
            int x = 0;
            x++;
        }
        for (int i = 0; i < parts.length; i += 2) {
            String[] ts = parts[i].split(",");
            String sub = parts[i + 1];
            //m30sSubs.add(sub);

            Float ts1 = Float.parseFloat(ts[0]);
            Float ts2 = Float.parseFloat(ts[1]);
            //m30sSubsStartTimes.add(ts1);
            currentSubs().add(sub, ts1, ts2);
        }

        if (first) {
            display30sSub();
        }
        setSeekButtons();
    }

    void display30sSub() {
        //if (m30sSubs != null) {
            //if (m30sSubs.size() > m30sSubsIndex) {
            if (currentSubs().count() > m30sSubsIndex) {
                setSubtitle(currentSubs().getSub(m30sSubsIndex));
                m30sSubsIndex++;
                float v = currentSubs().getStartTime(m30sSubsIndex);
                v *= 1000000;
                mNextSubTitleTime = (long)v;
                int x = 0;
                x++;
            }
       // }
    }

    SrtFile currentSubs() {
        return mSubs.get(mVideoIndex);
    }

    void setSubtitle(String s) {
        binding.sampleText.setText(s);
        binding.sampleTextDrop.setText(s);
        setSeekButtons();
    }

    void setSeekButtons() {
        boolean showFF = false;
        boolean showRew = false;
        if (currentSubs().count() > 0) {
            long posMs = mPlayer.getCurrentPosition();
            long lastSubStart = currentSubs().getStartTimeMs(currentSubs().count() - 2);

            //dont allow to jump into last 30s of subs
            lastSubStart -= 30 * 1000;
            if (posMs + seekJumpSecs * 1000 < lastSubStart) {
                showFF = true;
            }
            if (posMs > seekJumpSecs * 1000) {
                showRew = true;
            }
        }
        showSeekButtons(showFF, showRew);
    }

    void showSeekButtons(Boolean showFF, Boolean showRew) {
        binding.seekForward.setVisibility(showFF ? View.VISIBLE : View.INVISIBLE);
        binding.seekBack.setVisibility(showRew ? View.VISIBLE : View.INVISIBLE);
    }

    void statusFromWhisper(String s) {
        runOnUiThread(() -> {
         int x = 0;
         x++;
        });
    }

    @OptIn(markerClass = UnstableApi.class)
    void createPlayer() {
        if (mPlayer != null) {

        }
        mPlayer = new ExoPlayer.Builder(getApplicationContext()).build();

        mPlayer.addListener(
                new Player.Listener() {
                    @Override
                    public void onRenderedFirstFrame() {
                        int x = 0;
                        x++;
                    }
                    @Override
                    public void onIsPlayingChanged(boolean isPlaying) {
                        if (isPlaying) {

                        } else {
                            // stop();
                        }
                    }
                });


        mPlayer.setVideoFrameMetadataListener(new VideoFrameMetadataListener() {
            @Override
            public void onVideoFrameAboutToBeRendered(long presentationTimeUs, long releaseTimeNs, Format format, @Nullable MediaFormat mediaFormat) {
                mVideoPos = presentationTimeUs;
                long videoPosMs = presentationTimeUs / 1000;
                if (mVideoDuration - videoPosMs < 1000) {
                    runOnUiThread(() -> {
                        doStop();
                    });
                }
                if (mPlayStatus == PlayStatus.PLAYING_LOCAL || mPlayStatus == PlayStatus.PLAYING_LOCAL_ALL_SUBS_RECEIVED) {
                    if (mVideoPos >= mNextSubTitleTime) {
                        runOnUiThread(() -> {
                            display30sSub();
                        });
                    }
                }
            }
        });

        String firstVideoUri = "https://storage.googleapis.com/gtv-videos-bucket/sample/BigBuckBunny.mp4";
    }

    @OptIn(markerClass = UnstableApi.class)
    void loadVideo() {
        String name = mVideos.get(mVideoIndex);
        @SuppressLint("SdCardPath") Uri uri = Uri.parse(mAppPath + "/videos/" + name);
        createPlayer();
        binding.playerView.setPlayer(mPlayer);

        mPlayer.clearMediaItems();
        mPlayer.addMediaItem(MediaItem.fromUri(uri));
        mPlayer.prepare();


        mVideoDuration = setVideo(name);
    }

    void setVideoToPlay(int aIndex) {
        mVideoIndex = aIndex;
        loadVideo();
    }

    void enableVideoButtons(boolean aTf) {
        binding.video1.setEnabled(aTf);
        binding.video2.setEnabled(aTf);
        binding.video3.setEnabled(aTf);
        binding.video4.setEnabled(aTf);
        binding.video5.setEnabled(aTf);
        binding.video6.setEnabled(aTf);
    }

    void startProgressBar() {
        mHandler = new Handler();
        mTimer = new Timer();
        mTimerTask = new TimerTask() {
            public void run() {

                //use a handler to run a toast that shows the current timestamp
                mHandler.post(new Runnable() {
                    public void run() {
                        updateProgressBar();
                    }
                });
            }
        };
        mTimer.schedule(mTimerTask, 0, ProgressBarRateMs); //
        mProgressCount = 0;
        binding.progressBar.setVisibility(View.VISIBLE);
    }

    void stopProgressBar() {
        binding.progressBar.setVisibility(View.GONE);
        if (mTimer != null) {
            mTimer.cancel();
        }
    }

    void updateProgressBar() {
        mProgressCount++;
        int totalMs = DelayInSecs * 1000;
        float segments = (float) totalMs / ProgressBarRateMs;
        float c = mProgressCount;
        float pc = c / segments * 100;
        binding.progressBar.setProgress((int)pc);
        if (mProgressCount == segments) {
            stopProgressBar();
        }
    }

    void readVideoNames() throws IOException {
        FileInputStream inputStream = new FileInputStream(mAppPath + "/videos/list.txt");
        BufferedReader reader = new BufferedReader(new InputStreamReader(inputStream));
        String line;

        while ((line = reader.readLine()) != null) {
            mVideos.add(line);
        }
    }

    void startListeningForTranscriptions() {
        Runnable runnable1 = new Runnable() {
            public void run() {
                listenForTranscription();
            }
        };

        mWhisperThread = new Thread(runnable1);
        mWhisperThread.start();
    }

    public AssetManager getAppAssets() {
        return getApplicationContext().getAssets();
    }

    public String getAppStorage() {
        getAssets();
        return mAppPath;
    }

    void searchFor30sSubtitle(long ts) {
        m30sSubsIndex = currentSubs().searchForSub(ts);
        display30sSub();
    }

    void initSubs() {
        mSubs = new ArrayList<>();
        for (int i = 0; i < NUM_VIDS; i++) {
            mSubs.add(new SrtFile());
        }
    }

    public native String stringFromJNI();
    public native void listenForTranscription();
    public native void listenForStatusUpdates();
    public native void start(int delayInSecs);
    public native void stop();
    public native void pause();
    public native int setVideo(String aVideoNameWithoutExtension);
    public native void startMic(int delayInSecs);//== whisper chunk length
}
    /**
     * A native method that is implemented by the 'myapplication' native library,
     * which is packaged with this application.
     */
    //Java_com_sky_pi_1chuck_1poc_myapplication

