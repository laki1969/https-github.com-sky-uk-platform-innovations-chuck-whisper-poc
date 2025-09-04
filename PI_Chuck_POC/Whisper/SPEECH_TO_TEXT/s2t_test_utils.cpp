#include "s2t_test_utils.h"

void S2TTestUtils::print_tokens_list(const TOKENS_LIST& aList, const char* aMsg) {
#ifndef PRINT_TOKENS
    return;
#endif
    if (aMsg != nullptr)
        cout << aMsg << " -------------" << endl;

    for (TOKENS_TYPE t : aList) {
        cout << t << " ";
    }

    cout << endl;
}

void S2TTestUtils::print_tokens(const FINAL_TOKENS& aTokens, const char* aMsg) {
#ifndef PRINT_TOKENS
    return;
#endif
    if (aMsg != nullptr)
        cout << aMsg << " -------------" << endl;

    for (TOKENS_LIST l : aTokens) {
        print_tokens_list(l);
        cout << endl;
    }
}

void S2TTestUtils::print_sequences(const SEQUENCES& aSequences, const char* aMsg) {
#ifndef PRINT_TOKENS
    return;
#endif
    if (aMsg != nullptr)
        cout << aMsg << " -------------" << endl;

    for (TOKENS_SCORE_MAP m : aSequences) {
        print_token_scores_map(m);
    }
}

void S2TTestUtils::print_token_scores_map(const TOKENS_SCORE_MAP& aMap, const char* aMsg) {
#ifdef PRINT_TOKENS

    if (aMsg != nullptr)
        cout << aMsg << " -------------" << endl;

    int i = 0;
    for (auto it = aMap.begin(); it != aMap.end(); it++)
    {
        cout << i++ << ") ";
        print_tokens_list(it->first);
        cout << ": "
            << it->second
            << std::endl;
    }
#endif
}