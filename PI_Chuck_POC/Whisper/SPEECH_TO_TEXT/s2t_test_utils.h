#pragma once

#include <vector>
#include <string>
#include "dam_defs.h"
#include <iostream>
#include <fstream>

using namespace std;

class S2TTestUtils {
public:
    static void print_tokens(const FINAL_TOKENS& aTokens, const char* aMsg = nullptr);
    static void print_sequences(const SEQUENCES& aSequences, const char* aMsg = nullptr);
    static void print_tokens_list(const TOKENS_LIST& aList, const char* aMsg = nullptr);
    static void print_token_scores_map(const TOKENS_SCORE_MAP& aMap, const char* aMsg = nullptr);
};

