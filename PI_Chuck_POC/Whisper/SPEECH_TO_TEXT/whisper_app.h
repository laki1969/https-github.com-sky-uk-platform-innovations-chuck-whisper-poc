#pragma once

#include "whisper_model_QC.h"
#include "detokenizer.h"

class WhisperApp
{
public:
	WhisperApp(WhisperModelQC& aModel, Detokenizer& aTokenizer);
	std::string transcribe_single_chunk(const SPECTROGRAM& aMels);
    void Split30sIntoTimestampedLinesFromLastTokens(int aTimestampOffset);

private:
	void apply_timestamp_rules(LOGITS& aLogits, LOGITS& aLogProbs, TOKENS_LIST& aDecodedTokens);
	void log_softmax(const LOGITS& aSrc, LOGITS& aDst);
	LOGITS_TYPE logsumexp(const LOGITS& aSrc, int aStart = 0);
	WhisperModelQC whisper_;
    void Split30sIntoTimestampedLines(const TOKENS_LIST& aTokens, int aTimestampOffset);
    void add_segment(STRING_LIST& aLines, STRING_LIST& aTimestamps, STRING_LIST& aTimestampsSmall,
                     int aTimestampOffset, int aStart, int aEnd, const TOKENS_LIST& aSlicedTokens);

    std::string format_timestamp(float aSeconds);

  //  int num_decoder_blocks_;
//	int num_decoder_heads_;
//	int attention_dim_;
    int mean_decode_len_;
	//int hop_length_;
	//int sample_rate_;
	//int max_audio_seconds_;

	const int TOKEN_SOT = 50257;
	const int TOKEN_EOT = 50256;
	const int TOKEN_BLANK = 220;
	const int TOKEN_NO_TIMESTAMP = 50362;
	const int TOKEN_TIMESTAMP_BEGIN = 50363;
	const int TOKEN_NO_SPEECH = 50361;

    const float time_precision_ = 0.02;
    TOKENS_LIST decoded_tokens_;

    Detokenizer& tokenizer_;

    STRING_LIST timestamps_small_;
    STRING_LIST lines_;
    STRING_LIST timestamps_;


public:
    std::string get_timestamps_for_java() {
        std::string big;
        for (int i = 0; i < lines_.size(); i++) {
            big += timestamps_small_[i] + "^" + lines_[i] + "^";
        }
        return big;
    };
};

