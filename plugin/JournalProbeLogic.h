// JournalProbeLogic.h 0.1.0 (2026-12-09 10:10 CT) - SDK-free helpers for lsJournalProbe (the test plugin for a chart journal).
// Rassul 2026-12-09 10:05 CT "i want to know how to create a journal feature, which allows me to journal a trade by adding text to the
// chart", 10:06 "you need to see if irt will support this and not break. I want to be able to write a small paragraph", 10:09 "go".
// What the probe has to find out on his IRT: does the chart edit box (createControl kCtlEdit) open, how many characters it keeps, whether
// it takes line breaks, whether typing reaches IRT's own shortcuts, and whether a note drawn as a wrapped text box reads well.
// Note file rows: N|<bar RTDATE>|<price>|<CT local sec>|<text with \n escaped>   (one note per line, newest last)
#pragma once
#include <string>
#include <vector>
#include <cstdlib>
#include <cstdio>
#include <cmath>

namespace jpr {

static const char* const VERSION = "0.1.0";
static const size_t MAX_TEXT = 4000;   // a small paragraph is 300-600 characters; anything past this is cut and logged

struct Stats { size_t chars = 0, lines = 1, words = 0, crlf = 0, lf = 0, tabs = 0; };
inline Stats stats(const std::string& s)
{
    Stats r; r.chars = s.size(); bool inW = false;
    for (size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        if (c == '\r' && i + 1 < s.size() && s[i + 1] == '\n') { ++r.crlf; ++r.lines; ++i; inW = false; continue; }
        if (c == '\n' || c == '\r') { ++r.lf; ++r.lines; inW = false; continue; }
        if (c == '\t') ++r.tabs;
        const bool sp = c == ' ' || c == '\t';
        if (!sp && !inW) { ++r.words; inW = true; } else if (sp) inW = false;
    }
    return r;
}

// one line in the notes file: line breaks become \n, a backslash \\, the field separator | stays (text is the last field)
inline std::string escape(const std::string& s)
{
    std::string o; o.reserve(s.size() + 8);
    for (size_t i = 0; i < s.size() && i < MAX_TEXT; ++i) {
        const char c = s[i];
        if (c == '\r') { if (i + 1 < s.size() && s[i + 1] == '\n') ++i; o += "\\n"; }
        else if (c == '\n') o += "\\n";
        else if (c == '\\') o += "\\\\";
        else if ((unsigned char)c < 32 && c != '\t') o += ' ';
        else o += c;
    }
    return o;
}
inline std::string unescape(const std::string& s)
{
    std::string o; o.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) { const char n = s[i + 1]; if (n == 'n') { o += '\n'; ++i; continue; } if (n == '\\') { o += '\\'; ++i; continue; } }
        o += s[i];
    }
    return o;
}

// word wrap to at most `width` characters a line; existing line breaks kept; a word longer than the line is cut; at most maxLines
// (the last kept line ends in "..." when text was dropped)
inline std::vector<std::string> wrap(const std::string& text, size_t width, size_t maxLines)
{
    std::vector<std::string> out; if (width < 4) width = 4; if (maxLines < 1) maxLines = 1;
    bool cut = false;
    size_t p = 0; const std::string t = text;
    while (p <= t.size()) {
        size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size();
        std::string para = t.substr(p, e - p); if (!para.empty() && para.back() == '\r') para.pop_back();
        std::string line;
        size_t i = 0;
        if (para.empty()) out.push_back(std::string());
        while (i < para.size()) {
            while (i < para.size() && para[i] == ' ') ++i;
            size_t j = i; while (j < para.size() && para[j] != ' ') ++j;
            std::string w = para.substr(i, j - i); i = j;
            if (w.empty()) break;
            while (w.size() > width) { if (!line.empty()) { out.push_back(line); line.clear(); } out.push_back(w.substr(0, width)); w = w.substr(width); }
            if (line.empty()) line = w;
            else if (line.size() + 1 + w.size() <= width) line += " " + w;
            else { out.push_back(line); line = w; }
        }
        if (!line.empty()) out.push_back(line);
        if (e >= t.size()) break;
        p = e + 1;
    }
    if (out.empty()) out.push_back(std::string());
    if (out.size() > maxLines) { out.resize(maxLines); cut = true; }
    if (cut) { std::string& l = out.back(); if (l.size() + 3 > width) l = l.substr(0, width >= 3 ? width - 3 : 0); l += "..."; }
    return out;
}

struct Note { unsigned long dt = 0; double price = 0; long long ct = 0; std::string text; };

inline std::string fmt(const Note& n)
{
    char b[96]; std::snprintf(b, sizeof b, "N|%lu|%.6f|%lld|", n.dt, n.price, n.ct);
    return std::string(b) + escape(n.text) + "\n";
}
inline bool parseLine(const std::string& l, Note& n)
{
    if (l.size() < 8 || l.compare(0, 2, "N|") != 0) return false;
    size_t a = 2, b = l.find('|', a); if (b == std::string::npos) return false;
    size_t c = l.find('|', b + 1); if (c == std::string::npos) return false;
    size_t d = l.find('|', c + 1); if (d == std::string::npos) return false;
    char* e = nullptr;
    const std::string s1 = l.substr(a, b - a), s2 = l.substr(b + 1, c - b - 1), s3 = l.substr(c + 1, d - c - 1);
    const unsigned long dt = std::strtoul(s1.c_str(), &e, 10); if (s1.empty() || *e) return false;
    const double px = std::strtod(s2.c_str(), &e); if (s2.empty() || *e || !std::isfinite(px) || px <= 0) return false;
    const long long ct = std::strtoll(s3.c_str(), &e, 10); if (s3.empty() || *e) return false;
    std::string tx = l.substr(d + 1); while (!tx.empty() && (tx.back() == '\n' || tx.back() == '\r')) tx.pop_back();
    n.dt = dt; n.price = px; n.ct = ct; n.text = unescape(tx); return true;
}
inline std::vector<Note> parse(const std::string& all)
{
    std::vector<Note> v; size_t p = 0;
    while (p < all.size() && v.size() < 500) {
        size_t e = all.find('\n', p); if (e == std::string::npos) e = all.size();
        Note n; if (parseLine(all.substr(p, e - p), n)) v.push_back(n);
        p = e + 1;
    }
    return v;
}

} // namespace jpr
