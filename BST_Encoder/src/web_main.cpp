// Web interface for the BST Symbol Encoder / Decoder.
//
// A tiny dependency-free HTTP server (plain sockets) that serves web/index.html
// and a small JSON API on top of the existing EncoderDecoder / BST classes.
//
// Usage:  ./bst_web [port] [web_dir]      (defaults: 8080, "web")
// Then open http://localhost:8080 in a browser.

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "AVLTree.h"
#include "DictApi.h"
#include "ExtraMenu.h"
#include "Frequency.h"
#include "EncoderDecoder.h"
#include "Performance.h"

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #ifdef _MSC_VER
        #pragma comment(lib, "ws2_32.lib")
    #endif
    typedef SOCKET sock_t;
    #define CLOSE_SOCKET closesocket
    #define BAD_SOCKET INVALID_SOCKET
#else
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <sys/socket.h>
    #include <unistd.h>
    typedef int sock_t;
    #define CLOSE_SOCKET close
    #define BAD_SOCKET (-1)
#endif

using std::map;
using std::string;
using std::vector;

typedef map<string, string> Params;

// ======================= JSON helpers =======================

// Escapes a string. Bytes above 126 become \u00XX unless 'raw' is true,
// in which case they are passed through (keeps UTF-8 text intact).
static string jsonText(const string& s, bool raw)
{
    string out;
    out.reserve(s.size() + 16);
    out += '"';
    for (size_t i = 0; i < s.size(); i++)
    {
        unsigned char c = (unsigned char)s[i];
        if (c == '"')       out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (c < 32 || (c > 126 && !raw))
        {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", c);
            out += buf;
        }
        else out += (char)c;
    }
    return out + "\"";
}

static string jsonStr(const string& s)  { return jsonText(s, false); }
static string jsonChar(char c)          { return jsonText(string(1, c), false); }

static string jsonPath(const vector<char>& path)
{
    string out = "[";
    for (size_t i = 0; i < path.size(); i++)
        out += (i ? "," : "") + jsonChar(path[i]);
    return out + "]";
}

static string result(bool ok, const string& message)
{
    return string("{\"ok\":") + (ok ? "true" : "false") +
           ",\"message\":" + jsonStr(message) + "}";
}

static string pairsJson(const vector<std::pair<char, char> >& v)
{
    string out = "[";
    for (size_t i = 0; i < v.size(); i++)
    {
        if (i) out += ",";
        out += "{\"k\":" + jsonChar(v[i].first) + ",\"v\":" + jsonChar(v[i].second) + "}";
    }
    return out + "]";
}

static string treeJson(const Node* n)
{
    if (n == nullptr) return "null";
    return "{\"k\":" + jsonChar(n->key) + ",\"v\":" + jsonChar(n->value) +
           ",\"l\":" + treeJson(n->left) + ",\"r\":" + treeJson(n->right) + "}";
}

static string statsJson(const BST& t)
{
    int n = t.size();
    int ideal = 0;
    while ((1 << ideal) < n + 1) ideal++;           // smallest possible height

    vector<std::pair<char, char> > sorted = t.toVector(0);

    std::ostringstream out;
    out << "{\"nodes\":" << n
        << ",\"height\":" << t.height()
        << ",\"ideal\":" << ideal
        << ",\"balanced\":" << (t.isBalanced() ? "true" : "false")
        << ",\"min\":" << (sorted.empty() ? string("null") : jsonChar(sorted.front().first))
        << ",\"max\":" << (sorted.empty() ? string("null") : jsonChar(sorted.back().first))
        << "}";
    return out.str();
}

// ======================= Application state & routes =======================

static EncoderDecoder app;
static bool autosave = true;
static const char* SAVE_FILE = "mappings.txt";

static void maybeSave()
{
    if (autosave && !app.saveToFile(SAVE_FILE))
        std::cerr << "Warning: could not write " << SAVE_FILE << "\n";
}

static bool fileExists(const char* name)
{
    std::ifstream f(name);
    return f.good();
}

static bool singleChar(const Params& p, const char* name, char& out)
{
    Params::const_iterator it = p.find(name);
    if (it == p.end() || it->second.length() != 1) return false;
    unsigned char c = (unsigned char)it->second[0];
    if (c < 32 || c > 126) return false;
    out = (char)c;
    return true;
}

static string getParam(const Params& p, const char* name)
{
    Params::const_iterator it = p.find(name);
    return it == p.end() ? string() : it->second;
}

static string stateJson()
{
    const BST& t = app.originals();
    const BST& e = app.encodeds();
    vector<std::pair<char, char> > in = t.toVector(0);

    std::ostringstream out;
    out << "{\"count\":" << in.size()
        << ",\"autosave\":" << (autosave ? "true" : "false")
        << ",\"saveFile\":" << (fileExists(SAVE_FILE) ? "true" : "false")
        << ",\"tree\":" << treeJson(t.getRoot())
        << ",\"treeEnc\":" << treeJson(e.getRoot())
        << ",\"stats\":{\"orig\":" << statsJson(t) << ",\"enc\":" << statsJson(e) << "}"
        << ",\"inorder\":" << pairsJson(in)
        << ",\"preorder\":" << pairsJson(t.toVector(1))
        << ",\"postorder\":" << pairsJson(t.toVector(2)) << "}";
    return out.str();
}

static const char* BAD_CHAR = "Enter exactly one printable character.";

// Returns the JSON body; sets status to 404 for unknown routes.
static string coreRoute(const string& method, const string& path, const Params& p, int& status)
{
    status = 200;
    char a, b;
    string err, out;

    if (method == "GET" && path == "/api/state")
        return stateJson();

    if (method == "GET" && path == "/api/benchmark")
    {
        vector<PerfResult> r = runBenchmark();
        std::ostringstream s;
        s << "{\"ok\":true,\"rows\":[";
        for (size_t i = 0; i < r.size(); i++)
            s << (i ? "," : "") << "{\"size\":" << r[i].size << ",\"us\":" << r[i].meanUs << "}";
        s << "]}";
        return s.str();
    }

    if (method != "POST")
    {
        status = 404;
        return result(false, "Not found.");
    }

    // ---- add: also returns the BST path the new node was attached along ----
    if (path == "/api/add")
    {
        if (!singleChar(p, "original", a) || !singleChar(p, "encoded", b))
            return result(false, BAD_CHAR);

        vector<char> pathOrig, pathEnc;
        char ignored;
        app.findWithPath(false, a, ignored, pathOrig);
        app.findWithPath(true,  b, ignored, pathEnc);

        if (!app.tryAdd(a, b, err))
            return result(false, err);
        maybeSave();

        return "{\"ok\":true,\"message\":" + jsonStr("Mapping added: " + string(1, a) + " -> " + string(1, b)) +
               ",\"original\":" + jsonChar(a) + ",\"encoded\":" + jsonChar(b) +
               ",\"path\":" + jsonPath(pathOrig) + ",\"pathEnc\":" + jsonPath(pathEnc) + "}";
    }

    if (path == "/api/delete")
    {
        if (!singleChar(p, "original", a))
            return result(false, BAD_CHAR);

        vector<char> pathOrig, pathEnc;
        if (!app.findWithPath(false, a, b, pathOrig))      // b = its encoded symbol
            return result(false, "Mapping for '" + string(1, a) + "' not found.");

        char scratch;
        app.findWithPath(true, b, scratch, pathEnc);

        if (!app.tryDelete(a, err))
            return result(false, err);
        maybeSave();

        return "{\"ok\":true,\"message\":\"Mapping deleted.\",\"original\":" + jsonChar(a) +
               ",\"encoded\":" + jsonChar(b) +
               ",\"path\":" + jsonPath(pathOrig) + ",\"pathEnc\":" + jsonPath(pathEnc) + "}";
    }

    // ---- search by original character or by encoded symbol ----
    if (path == "/api/search")
    {
        if (!singleChar(p, "key", a))
            return result(false, BAD_CHAR);

        bool byEncoded = getParam(p, "by") == "encoded";
        vector<char> visited;
        bool found = app.findWithPath(byEncoded, a, b, visited);

        std::ostringstream s;
        s << "{\"ok\":" << (found ? "true" : "false")
          << ",\"message\":" << jsonStr(found ? "" : "Mapping not found!")
          << ",\"by\":" << jsonStr(byEncoded ? "encoded" : "original")
          << ",\"key\":" << jsonChar(a)
          << ",\"value\":" << (found ? jsonChar(b) : string("null"))
          << ",\"path\":" << jsonPath(visited) << "}";
        return s.str();
    }

    // ---- sentence conversion (auto / encode / decode) ----
    if (path == "/api/convert")
    {
        string text = getParam(p, "text");
        if (text.empty())
            return result(false, "Message cannot be empty!");

        string mode   = getParam(p, "mode");
        string policy = getParam(p, "policy");
        int stepLevel = std::atoi(getParam(p, "steps").c_str());   // 0 none, 1 steps, 2 steps+paths

        int pol = policy == "keep" ? POLICY_KEEP : policy == "skip" ? POLICY_SKIP : POLICY_ERROR;

        bool encode;
        if (mode == "encode")      encode = true;
        else if (mode == "decode") encode = false;
        else
        {
            int guess = app.detectMode(text);
            if (guess == 0)
                return result(false, "Nothing in this text matches any mapping.");
            encode = guess > 0;
        }

        vector<ConvertStep> steps;
        if (!app.convert(encode, text, pol, out, err, stepLevel > 0 && text.size() <= 200 ? &steps : nullptr))
            return result(false, err);

        // Characters kept unchanged while encoding that are also encoded symbols
        // would be decoded into something else later: warn about it.
        bool collision = false;
        if (encode && pol == POLICY_KEEP)
        {
            char ignored;
            for (size_t i = 0; i < text.size(); i++)
                if (!app.originals().search(text[i], ignored) && app.encodeds().search(text[i], ignored))
                    collision = true;
        }

        std::ostringstream s;
        s << "{\"ok\":true,\"mode\":" << jsonStr(encode ? "encode" : "decode")
          << ",\"warning\":" << jsonStr(collision
                ? "Some unmapped characters are also encoded symbols, so decoding will not restore them exactly."
                : "")
          << ",\"result\":" << jsonText(out, true) << ",\"steps\":";

        if (stepLevel > 0 && text.size() <= 200)
        {
            s << "[";
            for (size_t i = 0; i < steps.size(); i++)
            {
                s << (i ? "," : "") << "{\"f\":" << jsonChar(steps[i].from)
                  << ",\"t\":" << jsonChar(steps[i].to)
                  << ",\"a\":" << steps[i].action;
                if (stepLevel > 1)
                    s << ",\"p\":" << jsonPath(steps[i].path);
                s << "}";
            }
            s << "]";
        }
        else
            s << "null";

        s << "}";
        return s.str();
    }

    if (path == "/api/reset" || path == "/api/sample")
    {
        app.clear();
        if (path == "/api/sample")
            for (int i = 0; i < 26; i++)
                app.tryAdd(char('A' + i), char('!' + i), err);
        maybeSave();
        return result(true, path == "/api/sample" ? "Loaded sample mappings A-Z." : "All mappings cleared.");
    }

    if (path == "/api/generate")
    {
        string sets = getParam(p, "sets");
        string sources;
        if (sets.find("upper")  != string::npos) for (char c = 'A'; c <= 'Z'; c++) sources += c;
        if (sets.find("lower")  != string::npos) for (char c = 'a'; c <= 'z'; c++) sources += c;
        if (sets.find("digits") != string::npos) for (char c = '0'; c <= '9'; c++) sources += c;
        if (sets.find("space")  != string::npos) sources += ' ';
        if (sets.find("punct")  != string::npos) sources += ".,!?;:'\"-()";

        bool random = getParam(p, "method") == "random";
        int shift   = std::atoi(getParam(p, "shift").c_str());
        unsigned seed = (unsigned)std::strtoul(getParam(p, "seed").c_str(), nullptr, 10);
        bool shuffle = getParam(p, "shuffle") == "1";

        if (!app.generate(sources, random, shift, seed, shuffle, err))
            return result(false, err);
        maybeSave();

        std::ostringstream m;
        m << "Generated " << sources.size() << " mappings.";
        return result(true, m.str());
    }

    if (path == "/api/rebalance")
    {
        if (app.isEmpty())
            return result(false, "Nothing to balance.");
        app.rebalance();
        maybeSave();
        return result(true, "Trees rebuilt with minimum height.");
    }

    if (path == "/api/settings")
    {
        autosave = getParam(p, "autosave") == "1";
        if (autosave) maybeSave();
        return result(true, autosave ? "Autosave is on." : "Autosave is off.");
    }

    if (path == "/api/save")
    {
        if (!app.saveToFile(SAVE_FILE))
            return result(false, "Could not write mappings.txt.");
        return result(true, "Saved to mappings.txt.");
    }

    if (path == "/api/load")
    {
        int count = 0;
        if (!app.loadFromFile(SAVE_FILE, count, err))
            return result(false, err);
        std::ostringstream m;
        m << "Loaded " << count << " mappings from mappings.txt.";
        return result(true, m.str());
    }

    if (path == "/api/import")
    {
        int count = 0;
        if (!app.importText(getParam(p, "text"), count, err))
            return result(false, err);
        maybeSave();
        std::ostringstream m;
        m << "Imported " << count << " mappings.";
        return result(true, m.str());
    }

    status = 404;
    return result(false, "Not found.");
}

// ======================= Data structure features =======================
static Session session;
typedef vector<vector<string> > Rows;

static string table(bool ok, const string& message, const Rows& rows)
{
    string s = string("{\"ok\":") + (ok ? "true" : "false") + ",\"message\":" + jsonText(message, true) + ",\"rows\":[";
    for (size_t i = 0; i < rows.size(); i++)
    {
        s += i ? ",[" : "[";
        for (size_t j = 0; j < rows[i].size(); j++)
            s += (j ? "," : "") + jsonText(rows[i][j], true);
        s += "]";
    }
    return s + "]}";
}

static string num(double v) { std::ostringstream s; s << v; return s.str(); }

static string featureRoute(const string& cmd, const string& text)
{
    Rows rows;
    string msg, out, err;
    bool ok = true;

    if (cmd == "undo" || cmd == "redo" || cmd == "stacks")
    {
        if (cmd == "undo") { ok = session.undo.undo(app); msg = ok ? "Undone." : "Nothing to undo."; }
        if (cmd == "redo") { ok = session.undo.redo(app); msg = ok ? "Redone." : "Nothing to redo."; }
        if (ok && cmd != "stacks") maybeSave();
        rows = {{"Undo stack", num(session.undo.undoCount())}, {"Redo stack", num(session.undo.redoCount())},
                {"Current mappings", num(app.originals().size())}};
    }
    else if (cmd.compare(0, 4, "hist") == 0)
    {
        MessageHistory& h = session.history;
        if (cmd == "hist-encode" || cmd == "hist-decode")
        {
            bool enc = cmd == "hist-encode";
            ok = !text.empty() && (enc ? app.tryEncode(text, out, err) : app.tryDecode(text, out, err));
            if (ok) { if (enc) h.add(text, out); else h.addDecoded(text, out); msg = "Result: " + out; }
            else msg = text.empty() ? "Message cannot be empty." : err;
        }
        if (cmd == "hist-prev" && !h.previous()) { ok = false; msg = "No previous record."; }
        if (cmd == "hist-next" && !h.next())     { ok = false; msg = "No next record."; }
        if (cmd == "hist-delete") { ok = h.removeCurrent(); msg = ok ? "Record deleted." : "History is empty."; }
        rows.push_back({"Selected", "No.", "Original", "Encoded", "Decoded"});
        for (const Record& r : h.all())
            rows.push_back({h.current()->id == r.id ? "▶" : "", num(r.id), r.original, r.encoded, r.decoded});
    }
    else if (cmd.compare(0, 5, "queue") == 0)
    {
        CircularQueue& q = session.queue;
        if (cmd == "queue-add")
        {
            ok = !text.empty() && q.enqueue(text);
            msg = ok ? "Queued." : text.empty() ? "Message cannot be empty." : "Queue is full (overflow).";
        }
        if (cmd == "queue-run")
        {
            ok = !q.isEmpty();
            msg = ok ? "Processed in FIFO order." : "Queue is empty (underflow).";
            rows.push_back({"Message", "Encoded result"});
            while (q.dequeue(out))
            {
                string code;
                if (app.tryEncode(out, code, err)) { session.history.add(out, code); rows.push_back({out, code}); }
                else rows.push_back({out, "Error: " + err});
            }
        }
        else
        {
            rows.push_back({"Position", "Waiting message"});
            for (int i = 0; i < q.size(); i++) rows.push_back({num(i + 1), q.at(i)});
            if (msg.empty()) msg = num(q.size()) + " of " + num(CircularQueue::CAPACITY) + " slots used.";
        }
    }
    else if (cmd == "frequency")
    {
        FrequencyAnalyzer f(text);
        ok = !text.empty();
        msg = ok ? "Total: " + num(f.totalCharacters()) + " · Most: [" + f.mostFrequent() + "] · Least: [" + f.leastFrequent() + "]"
                 : "Message cannot be empty.";
        rows.push_back({"Character", "Frequency"});
        for (int c = 0; c < 256; c++)
            if (f.count(c)) rows.push_back({string(1, (char)c), num(f.count(c))});
    }
    else if (cmd == "compare")
    {
        Comparison c = compareTrees(app.originals());
        ok = c.keys > 0;
        msg = ok ? num(c.keys) + " identical mappings in both trees." : "Add mappings first.";
        rows = {{"Measure", "BST", "AVL"}, {"Height", num(c.bstHeight), num(c.avlHeight)},
                {"Worst comparisons", num(c.bstWorst), num(c.avlWorst)},
                {"Average comparisons", num(c.bstAverage), num(c.avlAverage)},
                {"Nanoseconds per search", num(c.bstNs), num(c.avlNs)}};
    }
    else { ok = false; msg = "Unknown feature."; }
    return table(ok, msg, rows);
}

static string filePreview(const string& s)
{
    string out;
    const size_t limit = 48;
    for (size_t i = 0; i < s.size() && out.size() < limit; i++)
    {
        unsigned char c = (unsigned char)s[i];
        if (c == '\r') continue;
        if (c == '\n') out += "\\n";
        else if (c < 32 || c > 126) out += '?';
        else out += (char)c;
    }
    if (s.size() > limit) out += "...";
    return out;
}

static string fileRoute(bool encode, const Params& p)
{
    const string text = getParam(p, "text");
    string fname = getParam(p, "filename");
    if (fname.empty()) fname = encode ? "original.txt" : "original_encoded.txt";

    string out, err;
    int lines = 0;
    const bool ok = encode
        ? app.tryEncodeFile(text, out, err, &lines)
        : app.tryDecodeFile(text, out, err, &lines);

    if (!ok)
        return result(false, err);

    std::ostringstream histTag;
    histTag << "[File " << (encode ? "Encode" : "Decode") << ": " << fname
            << " (" << text.size() << " B)] ";

    if (encode)
        session.history.add(histTag.str() + filePreview(text), filePreview(out));
    else
        session.history.addDecoded(filePreview(text), histTag.str() + filePreview(out));

    std::ostringstream msg;
    msg << (encode ? "Encoded " : "Decoded ") << out.size()
        << " character" << (out.size() == 1 ? "" : "s")
        << " across " << lines << " line" << (lines == 1 ? "" : "s") << ".";

    std::ostringstream json;
    json << "{\"ok\":true,\"message\":" << jsonStr(msg.str())
         << ",\"result\":" << jsonText(out, true)
         << ",\"chars\":" << out.size()
         << ",\"lines\":" << lines
         << ",\"mappingCount\":" << app.originals().size() << "}";
    return json.str();
}

static DictManager dictMgr;
static const char* DICT_SAVE_FILE = "dictionary_backup.txt";

// New feature routes, plus undo recording around the original routes.
static string route(const string& method, const string& path, const Params& p, int& status)
{
    status = 200;
    if (path.compare(0, 10, "/api/dict/") == 0)
        return handleDictRoute(dictMgr, method, path, p, autosave, DICT_SAVE_FILE, status);
    if (method == "POST" && path == "/api/encode-file")
        return fileRoute(true, p);
    if (method == "POST" && path == "/api/decode-file")
        return fileRoute(false, p);
    if (method == "POST" && path.compare(0, 7, "/api/x/") == 0)
        return featureRoute(path.substr(7), getParam(p, "text"));
    const string before = app.exportText();
    const string out = coreRoute(method, path, p, status);
    session.undo.record(before, app);
    return out;
}

// ======================= Minimal HTTP layer =======================

static int hexVal(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

static string urlDecode(const string& s)
{
    string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] == '+') out += ' ';
        else if (s[i] == '%' && i + 2 < s.size())
        {
            int hi = hexVal(s[i + 1]);
            int lo = hexVal(s[i + 2]);
            if (hi >= 0 && lo >= 0)
            {
                out += (char)((hi << 4) | lo);
                i += 2;
            }
            else out += s[i];
        }
        else out += s[i];
    }
    return out;
}

static Params parseForm(const string& body)
{
    Params p;
    size_t pos = 0;
    while (pos <= body.size())
    {
        size_t amp = body.find('&', pos);
        if (amp == string::npos) amp = body.size();
        string pair = body.substr(pos, amp - pos);
        size_t eq = pair.find('=');
        if (eq != string::npos)
            p[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
        pos = amp + 1;
    }
    return p;
}

static void sendAll(sock_t s, const string& data)
{
    size_t sent = 0;
    while (sent < data.size())
    {
        int n = (int)send(s, data.data() + sent, (int)(data.size() - sent), 0);
        if (n <= 0) return;
        sent += n;
    }
}

static void respond(sock_t s, int status, const string& type, const string& body)
{
    const char* text = status == 200 ? "OK" : status == 404 ? "Not Found" : status == 413 ? "Payload Too Large" : "Bad Request";
    std::ostringstream h;
    h << "HTTP/1.1 " << status << " " << text << "\r\n"
      << "Content-Type: " << type << "\r\n"
      << "Content-Length: " << body.size() << "\r\n"
      << "Cache-Control: no-store\r\n"
      << "Connection: close\r\n\r\n";
    sendAll(s, h.str() + body);
}

static bool readFile(const string& path, string& out)
{
    std::ifstream f(path.c_str(), std::ios::binary);
    if (!f) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

static void handleClient(sock_t client, const string& webDir)
{
    string data;
    char buf[4096];
    size_t headerEnd = string::npos;

    // Read until the end of the headers (cap header block at 64 KB)
    while (headerEnd == string::npos && data.size() < (64u << 10))
    {
        int n = (int)recv(client, buf, sizeof buf, 0);
        if (n <= 0) return;
        data.append(buf, n);
        headerEnd = data.find("\r\n\r\n");
    }
    if (headerEnd == string::npos)
    {
        respond(client, 400, "application/json; charset=utf-8", result(false, "Request headers too large."));
        return;
    }

    string head = data.substr(0, headerEnd);
    std::istringstream hs(head);
    string method, target, version;
    hs >> method >> target >> version;

    // Content-Length (case-insensitive search; cap body at 16 MB)
    const size_t MAX_BODY = 16u << 20;
    size_t contentLength = 0;
    string lower = head;
    for (size_t i = 0; i < lower.size(); i++) lower[i] = (char)std::tolower((unsigned char)lower[i]);
    size_t cl = lower.find("content-length:");
    if (cl != string::npos)
        contentLength = (size_t)std::strtoul(head.c_str() + cl + 15, nullptr, 10);
    if (contentLength > MAX_BODY)
    {
        respond(client, 413, "application/json; charset=utf-8",
                result(false, "Uploaded file exceeds the 16 MB server request limit."));
        return;
    }

    string body = data.substr(headerEnd + 4);
    if (body.size() < contentLength) body.reserve(contentLength);
    while (body.size() < contentLength)
    {
        int n = (int)recv(client, buf, sizeof buf, 0);
        if (n <= 0) break;
        body.append(buf, n);
    }
    if (body.size() < contentLength)
    {
        respond(client, 400, "application/json; charset=utf-8",
                result(false, "Incomplete request body received."));
        return;
    }
    if (body.size() > contentLength)
        body.resize(contentLength);

    string path = target.substr(0, target.find('?'));

    if (method == "GET" && (path == "/" || path == "/index.html"))
    {
        string page;
        if (readFile(webDir + "/index.html", page))
            respond(client, 200, "text/html; charset=utf-8", page);
        else
            respond(client, 404, "text/plain", "web/index.html not found. Run from the project folder or pass the web directory as the 2nd argument.");
        return;
    }

    if (method == "GET" && path == "/dict.js")
    {
        string js;
        if (readFile(webDir + "/dict.js", js))
            respond(client, 200, "application/javascript; charset=utf-8", js);
        else
            respond(client, 404, "text/plain", "web/dict.js not found.");
        return;
    }

    if (method == "GET" && path == "/api/export")
    {
        respond(client, 200, "text/plain; charset=utf-8", app.exportText());
        return;
    }

    if (path.compare(0, 5, "/api/") == 0)
    {
        int status;
        string json = route(method, path, parseForm(body), status);
        respond(client, status, "application/json; charset=utf-8", json);
        return;
    }

    respond(client, 404, "text/plain", "Not found");
}

int main(int argc, char* argv[])
{
    int    port   = argc > 1 ? std::atoi(argv[1]) : 8080;
    string webDir = argc > 2 ? argv[2] : "web";

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }
#endif

    sock_t server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == BAD_SOCKET)
    {
        std::cerr << "Could not create socket.\n";
        return 1;
    }

    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof yes);

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof addr);
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // local machine only
    addr.sin_port        = htons((unsigned short)port);

    if (bind(server, (sockaddr*)&addr, sizeof addr) != 0 || listen(server, 16) != 0)
    {
        std::cerr << "Could not listen on port " << port << " (is it already in use?).\n";
        return 1;
    }

    int loaded = 0;
    string loadError;
    if (fileExists(SAVE_FILE) && app.loadFromFile(SAVE_FILE, loaded, loadError))
        std::cout << "Loaded " << loaded << " saved mappings from " << SAVE_FILE << std::endl;

    ImportReport dictRep;
    if (fileExists(DICT_SAVE_FILE) && dictMgr.loadBackupFile(DICT_SAVE_FILE, dictRep))
        std::cout << "Loaded " << dictRep.inserted << " dictionary words from " << DICT_SAVE_FILE << std::endl;

    std::cout << "BST Encoder web interface running at http://localhost:" << port << "\n"
              << "Press Ctrl+C to stop." << std::endl;

    for (;;)
    {
        sock_t client = accept(server, nullptr, nullptr);
        if (client == BAD_SOCKET) continue;
        handleClient(client, webDir);
        CLOSE_SOCKET(client);
    }
}
