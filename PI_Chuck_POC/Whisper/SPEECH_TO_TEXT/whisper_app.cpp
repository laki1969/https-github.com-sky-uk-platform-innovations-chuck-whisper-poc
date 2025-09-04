#include "whisper_app.h"
#include "whisper_audio.h"

#include <math.h>
#include <numeric>

#include  "test_utils.h"

#include <sstream>

extern std::string APP_PATH;

WhisperApp::WhisperApp(WhisperModelQC& aModel, Detokenizer& aTokenizer)
: whisper_(aModel) , tokenizer_(aTokenizer)
{
	mean_decode_len_ = 224;
}

std::string WhisperApp::transcribe_single_chunk(const SPECTROGRAM& aMels) {
	LOGITS_TYPE NO_SPEECH_THR = 0.6f;

	K_CACHE k_cache_cross;
	V_CACHE v_cache_cross;

	whisper_.encoder(aMels, k_cache_cross, v_cache_cross);

   decoded_tokens_.clear();
   decoded_tokens_.push_back({ TOKEN_SOT });

	//TOKENS_LIST decoded_tokens_({ TOKEN_SOT });
	FINAL_TOKENS x;
	x.push_back(decoded_tokens_);

	int sample_len = mean_decode_len_;

    NumptyShape ks(whisper_.decoder_->get_input_shape(4));
    //NumptyShape ks ({6,8,64,224});
    K_CACHE k_cache_self = K_CACHE::zeros(ks);

    NumptyShape vs(whisper_.decoder_->get_input_shape(5));
   // NumptyShape vs ({6,8,224,64});
	V_CACHE v_cache_self = V_CACHE::zeros(vs);

	LOGITS_TYPE sum_logprobs = 0;

	for (int i = 0; i < sample_len; i++) {
		INDEX index = INDEX::zeros(NumptyShape({1, 1 }));
		index.at_2d(0, 0) = i;

		LOGITS logits;

		whisper_.decoder(x, index, k_cache_cross, v_cache_cross, k_cache_self, v_cache_self, logits);

		logits.set_shape(logits.shape[2]); // dmc HACK!

		if (i == 0) {
			logits[TOKEN_EOT] = -LOGITS_INF;
            LOGITS_TYPE x = logits[TOKEN_EOT];
			logits[TOKEN_BLANK] = -LOGITS_INF;
		}

		for (auto t : tokenizer_.non_speech_tokens) {
		    //DMC logits[t] = -LOGITS_INF;
		}

		LOGITS logprobs;
		apply_timestamp_rules(logits, logprobs, decoded_tokens_);

		if (i == 0) {
			LOGITS_TYPE no_speech_prob = exp((float)logprobs[TOKEN_NO_SPEECH]);
			if (no_speech_prob > NO_SPEECH_THR)
				break;
		}

		TOKENS_TYPE next_token = logits.argmax();
		if (next_token == TOKEN_EOT)
			break;

		sum_logprobs += logprobs[next_token];

		x.clear();
		TOKENS_LIST next_token_list({ next_token });
		x.push_back(next_token_list);


        decoded_tokens_.push_back(next_token);
		//S2TTestUtils::print_tokens_list(decoded_tokens_);
	}

    decoded_tokens_.removeFirstRow();
   //TestUtils::dumpT<int32_t>(APP_PATH + "/tokens.bin", decoded_tokens.data(), decoded_tokens.size());
	string text = tokenizer_.get_text(decoded_tokens_);

	return text;
}



void WhisperApp::apply_timestamp_rules(LOGITS& aLogits, LOGITS& aLogProbs, TOKENS_LIST& aTokens) {

	int SAMPLE_BEGIN = 1;
	float precision = 0.02f;  //# in second
	float max_initial_timestamp = 1.0;  //# in second
	int max_initial_timestamp_index = int(max_initial_timestamp / precision);

	aLogits[TOKEN_NO_TIMESTAMP] = -LOGITS_INF;

	TOKENS_LIST seq = aTokens;
	seq.removeFirstRow();

	bool last_was_timestamp = seq.size() >= 1 && seq[-1] >= TOKEN_TIMESTAMP_BEGIN;
	bool penultimate_was_timestamp = seq.size() < 2 || seq[-2] >= TOKEN_TIMESTAMP_BEGIN;

	if (last_was_timestamp) {
		if (penultimate_was_timestamp) {
			aLogits.set_range_from(TOKEN_TIMESTAMP_BEGIN, -LOGITS_INF);
		}
		else
		{
			aLogits.set_range_to(TOKEN_EOT, -LOGITS_INF);
		}
	}

	TOKENS_LIST timestamps;
	for (auto t : aTokens) {
		if (t >= TOKEN_TIMESTAMP_BEGIN) {
			timestamps.push_back(t);
		}
	}

	if (timestamps.size() > 0) {
		TOKENS_TYPE timestamp_last;
		if (last_was_timestamp && !penultimate_was_timestamp) {
			timestamp_last = timestamps[-1];
		}
		else {
			timestamp_last = timestamps[-1] + 1;
		}
		aLogits.set_range(TOKEN_TIMESTAMP_BEGIN, timestamp_last, -LOGITS_INF);
	}

	if (aTokens.size() == SAMPLE_BEGIN) {
		// # suppress generating non-timestamp tokens at the beginning
		aLogits.set_range(0, TOKEN_TIMESTAMP_BEGIN, -LOGITS_INF);

		//# apply the `max_initial_timestamp` option
		TOKENS_TYPE last_allowed = TOKEN_TIMESTAMP_BEGIN + max_initial_timestamp_index;
		aLogits.set_range_from(last_allowed + 1, -LOGITS_INF);
	}

	log_softmax(aLogits, aLogProbs);

	LOGITS_TYPE timestamp_logprob = logsumexp(aLogProbs, TOKEN_TIMESTAMP_BEGIN);
	LOGITS_TYPE max_text_token_logprob = aLogProbs.max_to(TOKEN_TIMESTAMP_BEGIN);

	if (timestamp_logprob > max_text_token_logprob) {
		aLogits.set_range_to(TOKEN_TIMESTAMP_BEGIN, -LOGITS_INF);
	}
}

void WhisperApp::log_softmax(const LOGITS& aSrc, LOGITS& aDst) {
	LOGITS_TYPE max = aSrc.max();

	for (LOGITS_TYPE v : aSrc) {
		aDst.push_back(exp((float)(v - max)));
	}
	
	LOGITS_TYPE sum = 0;
	for (LOGITS_TYPE v : aDst) {
		sum += v;
	}

	for (int i = 0; i < aDst.size(); i++) {
		LOGITS_TYPE v = aDst[i] / sum;
		aDst[i] = log((float)v);
	}
}

LOGITS_TYPE WhisperApp::logsumexp(const LOGITS& aSrc, int aStart) {
	LOGITS_TYPE sum_exp = 0;

	for (int i = aStart; i < aSrc.size(); i++)  {
		sum_exp += exp((float)aSrc[i]);
	}

	return log((float)sum_exp);
}

void WhisperApp::Split30sIntoTimestampedLinesFromLastTokens(int aTimestampOffset) {
    Split30sIntoTimestampedLines(decoded_tokens_, aTimestampOffset);
}

void WhisperApp::Split30sIntoTimestampedLines(const TOKENS_LIST& aTokens, int aTimestampOffset) {
    lines_.clear();
    timestamps_.clear();
    timestamps_small_.clear();

    std::vector<bool> timestamp_tokens;
    int s = aTokens.size();
    timestamp_tokens.resize(s);
    for (int i = 0; i < s; i++) {
        timestamp_tokens[i] = aTokens[i] >= TOKEN_TIMESTAMP_BEGIN;
    }

    std::vector<TOKENS_TYPE> consecutive;

    for (int i = 0; i < s - 1; i++) {
        if (timestamp_tokens[i] && timestamp_tokens[i + 1]) {
            consecutive.push_back(++i);
        }
    }

    if (consecutive.size() > 0) {
        int last_slice = 0;
        for (int current_slice : consecutive) {
            TOKENS_LIST sliced_tokens;
            aTokens.copy_range(sliced_tokens, last_slice, current_slice);
            int start_timestamp_position = sliced_tokens[0] - TOKEN_TIMESTAMP_BEGIN;
            int end_timestamp_position = sliced_tokens[-1] - TOKEN_TIMESTAMP_BEGIN;

            add_segment(lines_, timestamps_, timestamps_small_, aTimestampOffset, start_timestamp_position, end_timestamp_position, sliced_tokens);

            last_slice = current_slice;
        }
    } else { //WAAH
        //take the last timestamp till the end of this segment
        if (timestamp_tokens[timestamp_tokens.size() - 1]) {
            int last_timestamp_position = aTokens[-1] - TOKEN_TIMESTAMP_BEGIN;
            int duration = last_timestamp_position * time_precision_;
            add_segment(lines_, timestamps_, timestamps_small_, aTimestampOffset, 0, duration, aTokens);
        }
        int x = 0;
        x++;
    }
    int x = 0;
    x++;
}

void WhisperApp::add_segment(STRING_LIST& aLines, STRING_LIST& aTimestamps, STRING_LIST& aTimestampsSmall, int aTimestampOffset,int aStart, int aEnd, const TOKENS_LIST& aSlicedTokens) {
    int s  = aSlicedTokens.size();
    assert(s >= 2);

    TOKENS_LIST choppedTokens;
    aSlicedTokens.copy_range(choppedTokens, 1, s - 1);
    aLines.push_back(tokenizer_.get_text(choppedTokens));

    float start = aTimestampOffset + (float)aStart * time_precision_;
    float end = aTimestampOffset + (float)aEnd * time_precision_;

    std::string small = std::to_string(start) + "," + std::to_string(end);
    aTimestampsSmall.push_back(small);

    std::string st = "[";
    st += format_timestamp(start);
    st += " --> ";
    st += format_timestamp(end);
    st += "]";

    aTimestamps.push_back(st);
}

std::string WhisperApp::format_timestamp(float aSeconds) {
    int ms = aSeconds * 1000.0;

    int hours = ms / 3600000;
    ms -= hours * 3600000;

    int mins = ms / 60000;
    ms -= mins * 60000;

    int secs = ms / 1000;
    ms -= secs * 1000;

    std::ostringstream oss;
    oss << setfill('0')
         << setw(2) <<  mins << ':' << setw(2) << secs << ':' << setw(3) << ms;

    return oss.str();
}