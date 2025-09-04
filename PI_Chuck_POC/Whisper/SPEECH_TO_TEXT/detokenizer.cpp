#include "detokenizer.h"
#include <cassert>

#include "logging.h"
#include <fstream>
#include "test_utils.h"

Detokenizer::Detokenizer() {
    if (AndroidUtils::asset_manager() != nullptr) {
        AndroidUtils::load_from_assets("vocab.json", line_);
    } else {
        AndroidUtils::load_from_data_dir("vocab.json", line_);
    }
}

int Detokenizer::encode(char aChar) {
	if (aChar == ' ')
		return 220;

	assert(false);
	return 0;
}

extern std::string APP_PATH;

#ifdef ANDROID
void Detokenizer::load_from_assets(const std::string& aPath) {
    if (AndroidUtils::load_from_assets(aPath, line_))
        parse();
}
#endif

void Detokenizer::load_from_file(const std::string& aPath) {
    line_ = TestUtils::getVectorFromFile<signed char>(aPath);
    parse();
}

 void Detokenizer::parse() {
	enum { NEWWORD, INWORD, INWORDSLASH, COLON, NUMBER };
	int state = NEWWORD;
	string word;
	string number;

	for (int i = 1; i < line_.size() - 1; i++) {
		signed char c = line_[i];

		switch (state) {
		case NEWWORD:
			if (c == '\"') {
				state = INWORD;
				word = "";
			}
			else {
				assert(false);
			}
			break;

		case INWORD:
			if (c == '\\') {
				state = INWORDSLASH;
				break;
			}
			else if (c == '\"') {
				state = COLON;
			}
			else {
				word += c;
			}
			break;

		case INWORDSLASH:
			word += c;
			state = INWORD;
			break;

		case COLON:
			if (c == ':') {
				state = NUMBER;
				number = "";
			}
			else if (c == '\"') {
				break;
			}
			else {
				assert(false);
			}
			break;

		case NUMBER:
			if (c >= '0' && c <= '9') {
				number += c;
			}
			else if (c == ',') {
				add_word(word, number);
				state = NEWWORD;
			}
			else {
				assert(false);
			}
			break;

		default:
			assert(false);
			break;
		}
	}
	add_word(word, number);
	LOG(INFO) << "Done" << endl;
}

void Detokenizer::add_word(string& aWord, const string& aNumber) {
	int n = std::stoi(aNumber);
	dict_[n] = aWord;
	//cout << aWord << " : " << n << endl;
}


string Detokenizer::get_text(TOKENS_LIST& aTokens) {
	string text;
	for (auto t : aTokens) {
		string word = dict_[t];
		if (word.length() >= 2) {
			if (((signed char)word[0] == -60) && ((signed char)word[1] == -96)) {
				//new word
				text += " ";
				word.erase(word.begin());
				word.erase(word.begin());
			}
		}
		text += word;
	}
	return text;
}

string Detokenizer::get_text(FINAL_TOKENS& aTokens) {
	string text;
	for (TOKENS_LIST l : aTokens) {
		text += get_text(l);
	}
	return text;
}
