#include "Frequency.h"

FrequencyAnalyzer::FrequencyAnalyzer(const std::string& text) {
    for (unsigned char c : text) { ++freq[c]; ++total; }
}

std::string FrequencyAnalyzer::mostFrequent() const {
    int best = 0;
    std::string out;
    for (int c = 0; c < 256; ++c) {
        if (freq[c] > best) { best = freq[c]; out.clear(); }
        if (best > 0 && freq[c] == best) out += static_cast<char>(c);
    }
    return out;
}

std::string FrequencyAnalyzer::leastFrequent() const {
    int best = total + 1;
    std::string out;
    for (int c = 0; c < 256; ++c) {
        if (freq[c] == 0) continue;
        if (freq[c] < best) { best = freq[c]; out.clear(); }
        if (freq[c] == best) out += static_cast<char>(c);
    }
    return out;
}
