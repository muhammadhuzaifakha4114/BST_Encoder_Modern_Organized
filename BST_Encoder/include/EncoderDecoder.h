#ifndef ENCODER_DECODER_H
#define ENCODER_DECODER_H

#include <string>
#include <vector>
#include "BST.h"

// What to do with a character that has no mapping (web interface setting).
enum UnknownPolicy
{
    POLICY_ERROR = 0,   // stop with an error
    POLICY_KEEP  = 1,   // copy the character unchanged
    POLICY_SKIP  = 2    // drop the character
};

// One character of a conversion, with the BST search path that was followed.
struct ConvertStep
{
    char from;
    char to;
    int  action;            // 0 = mapped, 1 = kept unchanged, 2 = skipped
    std::vector<char> path; // keys visited in the BST
};

// Uses two BSTs to encode and decode messages:
//   originalTree : original character -> encoded symbol
//   encodedTree  : encoded symbol     -> original character
class EncoderDecoder
{
private:
    BST originalTree;
    BST encodedTree;

public:
    // ----- Console interface -----
    bool addMapping(char original, char encoded);
    bool deleteMapping(char original);

    void displayMappings() const;
    void searchMapping(char original) const;
    void displayTraversals() const;

    bool encodeMessage(const std::string& message, std::string& result) const;
    bool decodeMessage(const std::string& message, std::string& result) const;

    bool isEmpty() const;

    // ----- Quiet interface (used by the web version, no console output) -----
    void clear();
    bool tryAdd(char original, char encoded, std::string& error);
    bool tryDelete(char original, std::string& error);
    bool lookup(char original, char& encoded) const;
    bool tryEncode(const std::string& message, std::string& result, std::string& error) const;
    bool tryDecode(const std::string& message, std::string& result, std::string& error) const;
    bool convertFile(bool encode, const std::string& content,
                     std::string& result, std::string& error,
                     int* linesOut = nullptr) const;
    bool tryEncodeFile(const std::string& content, std::string& result,
                       std::string& error, int* linesOut = nullptr) const;
    bool tryDecodeFile(const std::string& content, std::string& result,
                       std::string& error, int* linesOut = nullptr) const;
    const BST& originals() const { return originalTree; }
    const BST& encodeds()  const { return encodedTree; }

    // Search in either tree and record the path taken.
    bool findWithPath(bool useEncodedTree, char key, char& value,
                      std::vector<char>& path) const;

    // Converts a whole sentence. steps may be nullptr.
    bool convert(bool encode, const std::string& message, int policy,
                 std::string& result, std::string& error,
                 std::vector<ConvertStep>* steps) const;

    // Guesses whether text is plain text (+1 = encode) or encoded (-1 = decode).
    // Returns 0 when no character matches any mapping.
    int detectMode(const std::string& message) const;

    // Rebuilds both trees so they are as short as possible.
    void rebalance();

    // Replaces all mappings with generated ones.
    //   sources       : characters to map (printable ASCII)
    //   randomMethod  : true = random symbols, false = shifted symbols
    //   shift         : shift amount for the shift method (1..93)
    //   seed          : random seed (0 = pick one from the clock)
    //   shuffleInsert : insert in random order (gives a balanced-ish tree)
    bool generate(const std::string& sources, bool randomMethod, int shift,
                  unsigned seed, bool shuffleInsert, std::string& error);

    // Save / load. Format: one "original_code encoded_code" pair per line.
    std::string exportText() const;
    bool importText(const std::string& text, int& count, std::string& error);
    bool saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path, int& count, std::string& error);
};

#endif // ENCODER_DECODER_H
