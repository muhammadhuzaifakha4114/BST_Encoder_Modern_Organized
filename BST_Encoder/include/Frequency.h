#ifndef FREQUENCY_H
#define FREQUENCY_H
#include <string>

// Array-based counting: one slot per possible byte value.
class FrequencyAnalyzer {
    int freq[256] = {0};
    int total = 0;
public:
    explicit FrequencyAnalyzer(const std::string& text);
    int count(int c) const { return freq[c]; }
    int totalCharacters() const { return total; }
    std::string mostFrequent() const;    // all tied characters
    std::string leastFrequent() const;   // ignores absent characters
};
#endif
