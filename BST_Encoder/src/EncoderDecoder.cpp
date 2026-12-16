#include "EncoderDecoder.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include <sstream>

using std::cout;
using std::endl;
using std::string;

bool EncoderDecoder::addMapping(char original, char encoded)
{
    char temp;

    if (originalTree.search(original, temp))
    {
        cout << "Error: Original character already exists.\n";
        return false;
    }

    if (encodedTree.search(encoded, temp))
    {
        cout << "Error: Encoded symbol already exists.\n";
        return false;
    }

    originalTree.insert(original, encoded);
    encodedTree.insert(encoded, original);

    cout << "Mapping added successfully!\n";
    return true;
}

void EncoderDecoder::displayMappings() const
{
    cout << "\nOriginal Character -> Encoded Symbol\n";
    cout << "-------------------------------------\n";

    originalTree.inorder();
}

void EncoderDecoder::searchMapping(char original) const
{
    char encoded;

    if (originalTree.search(original, encoded))
    {
        cout << "Original character: " << original << endl;
        cout << "Encoded symbol: " << encoded << endl;
    }
    else
    {
        cout << "Mapping not found!\n";
    }
}

bool EncoderDecoder::encodeMessage(const string& message, string& result) const
{
    result.clear();

    for (int i = 0; i < (int)message.length(); i++)
    {
        char encoded;

        if (!originalTree.search(message[i], encoded))
        {
            cout << "Error: No mapping found for character '"
                 << message[i] << "' at position " << i + 1 << ".\n";

            result.clear();
            return false;
        }

        result += encoded;
    }

    return true;
}

bool EncoderDecoder::decodeMessage(const string& message, string& result) const
{
    result.clear();

    for (int i = 0; i < (int)message.length(); i++)
    {
        char original;

        if (!encodedTree.search(message[i], original))
        {
            cout << "Error: Unknown encoded symbol '"
                 << message[i] << "' at position " << i + 1 << ".\n";

            result.clear();
            return false;
        }

        result += original;
    }

    return true;
}

bool EncoderDecoder::deleteMapping(char original)
{
    char encoded;

    if (!originalTree.search(original, encoded))
    {
        cout << "Mapping not found!\n";
        return false;
    }

    originalTree.remove(original);
    encodedTree.remove(encoded);

    cout << "Mapping deleted successfully!\n";
    return true;
}

void EncoderDecoder::displayTraversals() const
{
    cout << "\nINORDER TRAVERSAL\n";
    originalTree.inorder();

    cout << "\nPREORDER TRAVERSAL\n";
    originalTree.preorder();

    cout << "\nPOSTORDER TRAVERSAL\n";
    originalTree.postorder();
}

bool EncoderDecoder::isEmpty() const
{
    return originalTree.isEmpty();
}

// ---------- Quiet interface (used by the web version) ----------

static string describeChar(char c)
{
    if (c >= 32 && c <= 126)
        return string("'") + c + "'";

    std::ostringstream out;
    out << "byte " << (int)(unsigned char)c;
    return out.str();
}

void EncoderDecoder::clear()
{
    originalTree.clear();
    encodedTree.clear();
}

bool EncoderDecoder::tryAdd(char original, char encoded, string& error)
{
    char temp;

    if (originalTree.search(original, temp))
    {
        error = "Original character " + describeChar(original) + " already exists.";
        return false;
    }

    if (encodedTree.search(encoded, temp))
    {
        error = "Encoded symbol " + describeChar(encoded) + " already exists.";
        return false;
    }

    originalTree.insert(original, encoded);
    encodedTree.insert(encoded, original);
    return true;
}

bool EncoderDecoder::tryDelete(char original, string& error)
{
    char encoded;

    if (!originalTree.search(original, encoded))
    {
        error = "Mapping for " + describeChar(original) + " not found.";
        return false;
    }

    originalTree.remove(original);
    encodedTree.remove(encoded);
    return true;
}

bool EncoderDecoder::lookup(char original, char& encoded) const
{
    return originalTree.search(original, encoded);
}

bool EncoderDecoder::findWithPath(bool useEncodedTree, char key, char& value,
                                  std::vector<char>& path) const
{
    path.clear();
    return (useEncodedTree ? encodedTree : originalTree).searchPath(key, value, path);
}

bool EncoderDecoder::convert(bool encode, const string& message, int policy,
                             string& result, string& error,
                             std::vector<ConvertStep>* steps) const
{
    result.clear();
    if (steps) steps->clear();

    const BST& tree = encode ? originalTree : encodedTree;

    for (size_t i = 0; i < message.length(); i++)
    {
        ConvertStep step;
        step.from = message[i];
        step.to   = message[i];
        step.action = 0;

        char mapped;
        bool found = tree.searchPath(message[i], mapped, step.path);

        if (found)
        {
            step.to = mapped;
            result += mapped;
        }
        else if (policy == POLICY_KEEP)
        {
            step.action = 1;
            result += message[i];
        }
        else if (policy == POLICY_SKIP)
        {
            step.action = 2;
        }
        else
        {
            std::ostringstream out;
            out << (encode ? "No mapping for " : "Unknown encoded symbol ")
                << describeChar(message[i]) << " at position " << i + 1 << ".";
            error = out.str();
            result.clear();
            if (steps) steps->clear();
            return false;
        }

        if (steps) steps->push_back(step);
    }

    return true;
}

bool EncoderDecoder::tryEncode(const string& message, string& result, string& error) const
{
    return convert(true, message, POLICY_ERROR, result, error, nullptr);
}

bool EncoderDecoder::tryDecode(const string& message, string& result, string& error) const
{
    return convert(false, message, POLICY_ERROR, result, error, nullptr);
}

bool EncoderDecoder::convertFile(bool encode, const string& content,
                                 string& result, string& error,
                                 int* linesOut) const
{
    result.clear();
    if (linesOut) *linesOut = 0;

    if (content.empty())
    {
        error = "File is empty. Please upload a non-empty .txt file.";
        return false;
    }

    if (isEmpty())
    {
        error = "No character mappings exist. Create or load mappings before processing files.";
        return false;
    }

    char dummy;
    const bool spaceInOrig = originalTree.search(' ', dummy);
    const bool spaceInEnc  = encodedTree.search(' ', dummy);
    const BST& tree = encode ? originalTree : encodedTree;

    result.reserve(content.size());

    int line = 1;
    int col  = 1;

    for (size_t i = 0; i < content.size(); i++)
    {
        const char ch = content[i];
        const unsigned char uc = (unsigned char)ch;

        if (ch == '\r')
        {
            result += '\r';
            continue;
        }
        if (ch == '\n')
        {
            result += '\n';
            line++;
            col = 1;
            continue;
        }

        char mapped;
        if (tree.search(ch, mapped))
        {
            result += mapped;
            col++;
            continue;
        }

        // Preserve spaces when unmapped only if doing so cannot collide with encoded symbols.
        if (ch == ' ' && (encode ? !spaceInEnc : (!spaceInOrig && !spaceInEnc)))
        {
            result += ' ';
            col++;
            continue;
        }

        std::ostringstream out;
        const size_t pos = i + 1;
        if (uc == 0)
        {
            out << "Invalid file content: NUL byte (0x00) at line " << line
                << ", column " << col << " (position " << pos
                << "). Binary files are not supported.";
        }
        else if (uc < 32)
        {
            out << "Unsupported control character (" << describeChar(ch) << ") at line "
                << line << ", column " << col << " (position " << pos << ").";
        }
        else if (uc > 126)
        {
            out << "Unsupported non-ASCII character (byte " << (int)uc << ") at line "
                << line << ", column " << col << " (position " << pos
                << "). Only mapped printable ASCII characters and line breaks are supported.";
        }
        else if (encode)
        {
            if (ch == ' ' && spaceInEnc)
                out << "Missing mapping for space ' ' at line " << line
                    << ", column " << col << " (position " << pos
                    << "); cannot preserve unmapped because ' ' is used as an encoded symbol.";
            else
                out << "Missing mapping for character " << describeChar(ch) << " at line "
                    << line << ", column " << col << " (position " << pos << ").";
        }
        else
        {
            out << "Invalid encoded content: unknown encoded symbol " << describeChar(ch)
                << " at line " << line << ", column " << col << " (position " << pos << ").";
        }

        error = out.str();
        result.clear();
        return false;
    }

    if (linesOut) *linesOut = line;
    return true;
}

bool EncoderDecoder::tryEncodeFile(const string& content, string& result,
                                   string& error, int* linesOut) const
{
    return convertFile(true, content, result, error, linesOut);
}

bool EncoderDecoder::tryDecodeFile(const string& content, string& result,
                                   string& error, int* linesOut) const
{
    return convertFile(false, content, result, error, linesOut);
}

int EncoderDecoder::detectMode(const string& message) const
{
    int asOriginal = 0, asEncoded = 0;
    char temp;

    for (size_t i = 0; i < message.length(); i++)
    {
        if (originalTree.search(message[i], temp)) asOriginal++;
        if (encodedTree.search(message[i], temp))  asEncoded++;
    }

    if (asOriginal == 0 && asEncoded == 0)
        return 0;

    return (asOriginal >= asEncoded) ? 1 : -1;
}

// ---------- Balancing ----------

typedef std::vector<std::pair<char, char> > PairList;

// Inserting the middle element first, then the middles of each half,
// produces a tree of minimum height.
static void fillBalanced(BST& tree, const PairList& sorted, int low, int high)
{
    if (low > high)
        return;

    int mid = (low + high) / 2;
    tree.insert(sorted[mid].first, sorted[mid].second);

    fillBalanced(tree, sorted, low, mid - 1);
    fillBalanced(tree, sorted, mid + 1, high);
}

void EncoderDecoder::rebalance()
{
    PairList byOriginal = originalTree.toVector(0);   // sorted by original key
    PairList byEncoded;

    for (size_t i = 0; i < byOriginal.size(); i++)
        byEncoded.push_back(std::make_pair(byOriginal[i].second, byOriginal[i].first));

    std::sort(byEncoded.begin(), byEncoded.end());    // sorted by encoded key

    clear();
    fillBalanced(originalTree, byOriginal, 0, (int)byOriginal.size() - 1);
    fillBalanced(encodedTree,  byEncoded,  0, (int)byEncoded.size() - 1);
}

// ---------- Auto-generate mappings ----------

bool EncoderDecoder::generate(const string& sources, bool randomMethod, int shift,
                              unsigned seed, bool shuffleInsert, string& error)
{
    if (sources.empty())
    {
        error = "Choose at least one character set.";
        return false;
    }

    const int POOL = 94;                 // symbols '!' (33) .. '~' (126)
    shift = ((shift % POOL) + POOL) % POOL;

    if (!randomMethod && shift == 0)
    {
        error = "Shift must not be a multiple of 94 (characters would map to themselves).";
        return false;
    }

    if (seed == 0)
        seed = (unsigned)std::chrono::steady_clock::now().time_since_epoch().count();

    std::mt19937 rng(seed);

    std::vector<char> pool;
    for (int c = 33; c <= 126; c++)
        pool.push_back((char)c);

    PairList pairs;

    if (randomMethod)
    {
        std::shuffle(pool.begin(), pool.end(), rng);

        for (size_t i = 0; i < sources.size(); i++)
            pairs.push_back(std::make_pair(sources[i], pool[i]));
    }
    else
    {
        std::vector<bool> used(POOL, false);
        bool hasSpace = false;

        for (size_t i = 0; i < sources.size(); i++)
        {
            if (sources[i] == ' ')
            {
                hasSpace = true;
                continue;
            }

            int index = ((sources[i] - 33) + shift) % POOL;
            used[index] = true;
            pairs.push_back(std::make_pair(sources[i], (char)(33 + index)));
        }

        if (hasSpace)   // space has no slot of its own: take the next free symbol
        {
            int index = shift;
            while (used[index]) index = (index + 1) % POOL;
            pairs.push_back(std::make_pair(' ', (char)(33 + index)));
        }
    }

    if (shuffleInsert)
        std::shuffle(pairs.begin(), pairs.end(), rng);
    else
        std::sort(pairs.begin(), pairs.end());

    clear();

    for (size_t i = 0; i < pairs.size(); i++)
    {
        originalTree.insert(pairs[i].first, pairs[i].second);
        encodedTree.insert(pairs[i].second, pairs[i].first);
    }

    return true;
}

// ---------- Save / load ----------

string EncoderDecoder::exportText() const
{
    std::ostringstream out;

    out << "# BST Encoder mappings: <original ascii code> <encoded ascii code>\n";
    out << "# Lines starting with # (and anything after a #) are comments.\n";

    // Preorder keeps the same tree shape when the file is loaded again.
    PairList list = originalTree.toVector(1);

    for (size_t i = 0; i < list.size(); i++)
    {
        out << (int)(unsigned char)list[i].first << " "
            << (int)(unsigned char)list[i].second
            << "   # " << list[i].first << " -> " << list[i].second << "\n";
    }

    return out.str();
}

bool EncoderDecoder::importText(const string& text, int& count, string& error)
{
    PairList list;
    std::set<char> seenOriginal, seenEncoded;

    std::istringstream input(text);
    string line;
    int lineNumber = 0;

    while (std::getline(input, line))
    {
        lineNumber++;

        size_t hash = line.find('#');
        if (hash != string::npos)
            line = line.substr(0, hash);

        std::istringstream fields(line);
        int a, b;
        string extra;

        if (!(fields >> a))
            continue;                                   // blank line

        std::ostringstream where;
        where << "Line " << lineNumber << ": ";

        if (!(fields >> b) || (fields >> extra))
        {
            error = where.str() + "expected exactly two numbers.";
            return false;
        }

        if (a < 32 || a > 126 || b < 32 || b > 126)
        {
            error = where.str() + "codes must be printable ASCII (32-126).";
            return false;
        }

        if (!seenOriginal.insert((char)a).second || !seenEncoded.insert((char)b).second)
        {
            error = where.str() + "duplicate original character or encoded symbol.";
            return false;
        }

        list.push_back(std::make_pair((char)a, (char)b));
    }

    clear();

    for (size_t i = 0; i < list.size(); i++)
    {
        originalTree.insert(list[i].first, list[i].second);
        encodedTree.insert(list[i].second, list[i].first);
    }

    count = (int)list.size();
    return true;
}

bool EncoderDecoder::saveToFile(const string& path) const
{
    std::ofstream file(path.c_str());
    if (!file)
        return false;

    file << exportText();
    return file.good();
}

bool EncoderDecoder::loadFromFile(const string& path, int& count, string& error)
{
    std::ifstream file(path.c_str());
    if (!file)
    {
        error = "Saved file '" + path + "' not found.";
        return false;
    }

    std::ostringstream content;
    content << file.rdbuf();

    return importText(content.str(), count, error);
}
