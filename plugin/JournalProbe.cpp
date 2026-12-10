/********************************************************************************
 *  JournalProbe.cpp  --  Investor/RT RTX extension  lsJournalProbe "Journal Probe"  0.1.0  (2026-12-09)
 *
 *  A TEST plugin before the chart journal is built. Rassul 2026-12-09 10:05 CT "i want to know how to create a journal feature, which
 *  allows me to journal a trade by adding text to the chart", 10:06 "you need to see if irt will support this and not break. I want to
 *  be able to write a small paragraph", 10:09 "go".
 *
 *  ADD it once to the PRICE pane. Then:
 *    - Ctrl+click a candle: IRT's own edit box (createControl kCtlEdit) opens next to it with Save / Cancel buttons;
 *    - type a small paragraph (try Enter for a new line), press Save: the note is kept and drawn as a wrapped text box at that candle;
 *    - click a note's square: show / hide its text; Shift+click the square: delete the note.
 *  Everything the probe learns goes to lsFlexLevels\Journal\probe.txt (every create result, every edit-box change with its length and
 *  line breaks, every key IRT passes to the plugin, Save / Cancel). Notes: lsFlexLevels\Journal\<MKT>-<spb>.txt.
 *  Crash guard: guard.txt is written just before the edit box is created and removed right after; if IRT dies inside that call the
 *  file is still there at the next start and the probe never opens the box again (logged) until the file is moved away.
 *  No settings. Never touches orders.
 ********************************************************************************/
#ifndef NOMINMAX
#define NOMINMAX
#endif
#if defined(_WIN32)
#include <windows.h>     // BEFORE irtsdk.h
#include <direct.h>
#endif
#include "irtsdk.h"
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#include "JournalProbeLogic.h"
#include "HostSlot.h"
#define LSPERF_PLUGIN "JournalProbe"
#include "PerfGuard.h"
#include "SettingsGuard.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include <sys/stat.h>
#if defined(_MSC_VER)
#pragma comment(lib, "user32.lib")
#endif
#if defined(_WIN32)
#define JPR_SEP "\\"
#else
#define JPR_SEP "/"
#endif

#define JPR_VERSION "0.2.0"   // 0.2.0 (2026-12-09 review): Save / Cancel close the box on the next draw (not inside their own click), a half-made box is always removed, the box stays inside the pane, Esc closes it, notes are merged with the file on every save / delete (two charts on one market), the candle times refresh when the last candle changes
#define JPR_NAME "JournalProbe"
enum { ID_EDIT = 5001, ID_SAVE = 5002, ID_CANCEL = 5003 };
static const int BOX_W = 360, BOX_H = 96, TXT_W = 300, LINE_H = 15, MAX_LINES = 14;

static bool jprKey(int vk) {
#if defined(_WIN32)
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
#else
    (void)vk; return false;
#endif
}
static std::string jprDir() {
    const char* up = std::getenv("USERPROFILE"); if (!up || !*up) return std::string();
    return std::string(up) + JPR_SEP "InvestorRT" JPR_SEP "rtx" JPR_SEP "lsFlexLevels" JPR_SEP "Journal";
}
static void jprMkdir(const std::string& d) {
    if (d.empty()) return;
#if defined(_WIN32)
    const std::string parent = d.substr(0, d.find_last_of("\\/")); _mkdir(parent.c_str()); _mkdir(d.c_str());
#endif
}
static bool jprExists(const std::string& p) { struct stat st; return !p.empty() && stat(p.c_str(), &st) == 0; }
static bool jprRead(const std::string& p, std::string& out) {
    out.clear(); FILE* f = std::fopen(p.c_str(), "rb"); if (!f) return false; char b[4096]; size_t n;
    while ((n = std::fread(b, 1, sizeof b, f)) > 0) { out.append(b, n); if (out.size() > 512 * 1024) break; }
    std::fclose(f); return true;
}
static bool jprWrite(const std::string& path, const std::string& text) {   // .tmp -> old to .bak -> rename -> restore .bak on failure
    const std::string tmp = path + ".tmp", bak = path + ".bak";
    FILE* f = std::fopen(tmp.c_str(), "wb"); if (!f) return false;
    const bool w = std::fwrite(text.data(), 1, text.size(), f) == text.size(); const bool fl = std::fflush(f) == 0; std::fclose(f);
    if (!w || !fl) { std::remove(tmp.c_str()); return false; }
    std::remove(bak.c_str()); const bool had = std::rename(path.c_str(), bak.c_str()) == 0;
    if (std::rename(tmp.c_str(), path.c_str()) != 0) { if (had) std::rename(bak.c_str(), path.c_str()); std::remove(tmp.c_str()); return false; }
    return true;
}

struct JPState {
    bool keyed = false; std::string mkt; int spb = 0;
    std::string notesPath, logPath, guardPath;
    bool disabled = false;                 // the crash guard was found: never open the box again
    std::vector<jpr::Note> notes; int show = -1;
    std::vector<unsigned long> T;          // every candle's RTDATE
    bool open = false; unsigned long oDt = 0; double oPx = 0; int ctlMade = 0;
    size_t maxLen = 0; int changes = 0, keys = 0, logged = 0;
    std::vector<int> mx, my;               // the squares drawn last time (screen x, y) by note index
    std::string closePending;              // (0.2.0) a close asked inside a control event, done on the next draw / calc
    int pl = 0, pr = 0, pt = 0, pb = 0;    // (0.2.0) the pane last drawn (screen), to keep the box inside it
};

class JournalProbe : public cppExtension {
public:
    SS_SAFE_DIALOG(JournalProbe, JPR_NAME)
    JournalProbe() : cppExtension() {}
    virtual int parmsLoadBody(void)  { return RTX_OK; }
    virtual int parmsApplyBody(void) { return RTX_OK; }
    virtual int parmsUpdtBody(unsigned int) { return RTX_OK; }
    virtual int draw(void);
    virtual int mouse(RTX_EVENT* ev);
    virtual int control(RTX_EVENT* ev);
    virtual int keyboard(RTX_EVENT* ev);
    HostSlot<JPState> slot_;
    void clear() { JPState* S = slot_.get(this, false); if (S && S->open) closeBox(*S, "chart closed"); slot_.release(this); }
    void pump();
    void log(JPState& S, const std::string& line);
    void save(JPState& S);
    void merge(JPState& S, const jpr::Note* add, const jpr::Note* del);
    void settle(JPState& S) { if (!S.closePending.empty()) { const std::string w = S.closePending; S.closePending.clear(); closeBox(S, w.c_str()); } }
    void closeBox(JPState& S, const char* why);
    long long localSec(RTDATE d);
    int barOf(const JPState& S, unsigned long dt) const;
};

int cppExtension::init(void) { return RTX_OK; }
int cppExtension::setup(void) { setParameterVersion(1); return RTX_OK; }
int cppExtension::done(void) { static_cast<JournalProbe*>(this)->clear(); return RTX_OK; }
int cppExtension::destroy(void) { static_cast<JournalProbe*>(this)->clear(); return RTX_OK; }
int cppExtension::calc(int) { LSPERF_SCOPE(LSPERF_PLUGIN, "calc"); JournalProbe* me = static_cast<JournalProbe*>(this); try { me->pump(); } catch (...) {} return RTX_OK; }

long long JournalProbe::localSec(RTDATE d) {
    struct tm t; std::memset(&t, 0, sizeof t);
    if (!getLocaltime(d, &t)) return 0;
    return (long long)t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}

void JournalProbe::log(JPState& S, const std::string& line) {
    if (S.logPath.empty() || S.logged >= 400) return;
    jprMkdir(jprDir());
    FILE* f = std::fopen(S.logPath.c_str(), "ab"); if (!f) return;
    std::time_t now = std::time(nullptr); char tb[32] = { 0 }; std::strftime(tb, sizeof tb, "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    std::fprintf(f, "%s %s %d v%s | %s\n", tb, S.mkt.c_str(), S.spb, JPR_VERSION, line.c_str()); std::fflush(f); std::fclose(f);
    ++S.logged;
}

void JournalProbe::save(JPState& S) {
    if (S.notesPath.empty()) return;
    jprMkdir(jprDir());
    std::string all; for (const jpr::Note& n : S.notes) all += jpr::fmt(n);
    if (!jprWrite(S.notesPath, all)) log(S, "notes file write FAILED");
}

// (0.2.0) re-read the file, then add / remove one note, then write: a second chart on the same market keeps its notes
static bool jprSame(const jpr::Note& a, const jpr::Note& b) { return a.dt == b.dt && a.ct == b.ct && a.text == b.text; }
void JournalProbe::merge(JPState& S, const jpr::Note* add, const jpr::Note* del) {
    std::string txt; std::vector<jpr::Note> cur; if (jprRead(S.notesPath, txt)) cur = jpr::parse(txt);
    for (const jpr::Note& n : S.notes) { bool have = false; for (const jpr::Note& c : cur) if (jprSame(c, n)) { have = true; break; } if (!have && !(del && jprSame(*del, n))) cur.push_back(n); }
    if (del) cur.erase(std::remove_if(cur.begin(), cur.end(), [&](const jpr::Note& c) { return jprSame(c, *del); }), cur.end());
    if (add) cur.push_back(*add);
    if (cur.size() > 500) cur.erase(cur.begin(), cur.begin() + (long)(cur.size() - 500));
    S.notes = cur; save(S);
}

void JournalProbe::pump() {
    JPState* S = slot_.get(this, true); if (!S) return;
    char rb[64] = { 0 }; const char* rs = getRootSymbol(rb); std::string mkt = rs ? rs : "";
    for (char& c : mkt) if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = '_';
    int spb = getSecondsPerBar(); if (spb < 0) spb = 0;
    if (mkt.empty() || spb <= 0) return;
    if (!S->keyed || mkt != S->mkt || spb != S->spb) {
        S->mkt = mkt; S->spb = spb; S->keyed = true;
        const std::string d = jprDir();
        S->notesPath = d.empty() ? std::string() : d + JPR_SEP + mkt + "-" + std::to_string(spb) + ".txt";
        S->logPath = d.empty() ? std::string() : d + JPR_SEP + "probe.txt";
        S->guardPath = d.empty() ? std::string() : d + JPR_SEP + "guard.txt";
        S->disabled = jprExists(S->guardPath);
        log(*S, std::string("loaded on the chart") + (S->disabled ? " - guard.txt FOUND: IRT stopped inside the last box opening, the box stays off" : ""));
        std::string txt; S->notes.clear(); if (jprRead(S->notesPath, txt)) S->notes = jpr::parse(txt);
        S->show = S->notes.empty() ? -1 : (int)S->notes.size() - 1;
    }
    const long n = getBarCount(); if (n < 1) return;
    settle(*S);
    RTARRAYI times(barDateTime); if ((long)times.count < n) return;
    if ((long)S->T.size() != n || S->T.back() != (unsigned long)(RTDATE)times[n - 1] || S->T.front() != (unsigned long)(RTDATE)times[0]) {   // (0.2.0) also when the last / first candle changed
        S->T.assign((size_t)n, 0); for (long i = 0; i < n; ++i) S->T[(size_t)i] = (unsigned long)(RTDATE)times[i];
    }
}

int JournalProbe::barOf(const JPState& S, unsigned long dt) const {
    for (int i = (int)S.T.size() - 1; i >= 0; --i) if (S.T[(size_t)i] <= dt) return S.T[(size_t)i] == dt ? i : (i + 1 < (int)S.T.size() ? i + 1 : i);
    return -1;
}

void JournalProbe::closeBox(JPState& S, const char* why) {
    if (!S.open && S.ctlMade == 0) return;   // (0.2.0) a half-made box (edit failed, buttons made) is removed too
    const int a = destroyControl(ID_EDIT), b = destroyControl(ID_SAVE), c = destroyControl(ID_CANCEL);
    char m[160]; std::snprintf(m, sizeof m, "box closed (%s): destroyControl edit %d save %d cancel %d; changes %d, longest %zu, keys seen %d", why, a, b, c, S.changes, S.maxLen, S.keys);
    log(S, m); S.open = false; S.ctlMade = 0;
}

int JournalProbe::mouse(RTX_EVENT* ev) {
    if (!ev) return RTX_FAIL;
    JPState* S = slot_.get(this, false); if (!S || !S->keyed) return RTX_FAIL;
    try {
        if (ev->type != E_MOUSE_CLICK) return RTX_FAIL;
        const BARPOINT& p = ev->v.drawtool.where.point;
        const bool ctrl = ev->v.drawtool.control || jprKey(VK_CONTROL), shift = ev->v.drawtool.shift || jprKey(VK_SHIFT);
        // a note's square: click = show / hide its text, Shift+click = delete
        for (size_t k = 0; k < S->mx.size() && k < S->notes.size(); ++k) {
            if (S->mx[k] < 0) continue;
            if (std::abs((int)p.h - S->mx[k]) <= 7 && std::abs((int)p.v - S->my[k]) <= 7) {
                if (shift) { const jpr::Note d = S->notes[k]; merge(*S, nullptr, &d); S->show = -1; log(*S, "note deleted"); }
                else S->show = (S->show == (int)k) ? -1 : (int)k;
                invalidateChart(false); return RTX_OK;
            }
        }
        if (!ctrl) return RTX_FAIL;                       // IRT keeps every plain click
        S->closePending.clear(); if (S->open || S->ctlMade) { closeBox(*S, "new Ctrl+click"); }
        if (S->disabled) { log(*S, "Ctrl+click ignored: guard.txt is there (the box crashed IRT once)"); return RTX_OK; }
        if (p.iBarNumber < 0 || !std::isfinite(p.price) || p.price <= 0) { log(*S, "Ctrl+click without a candle / price"); return RTX_FAIL; }
        S->oDt = (unsigned long)p.dt; S->oPx = p.price; S->changes = 0; S->maxLen = 0; S->keys = 0;
        { char m[160]; std::snprintf(m, sizeof m, "Ctrl+click bar %d price %.2f at x %d y %d", p.iBarNumber, (double)p.price, (int)p.h, (int)p.v); log(*S, m); }
        jprMkdir(jprDir());
        if (FILE* g = std::fopen(S->guardPath.c_str(), "wb")) { std::fputs("opening the edit box\n", g); std::fclose(g); }
        int bx = (int)p.h + 14, by = (int)p.v - 10; const int tw = std::max(BOX_W, 72 + 64), th = BOX_H + 6 + 24;   // (0.2.0) kept inside the pane
        if (S->pr > S->pl) { if (bx + tw > S->pr - 4) bx = (int)p.h - 14 - tw; bx = std::max(bx, S->pl + 4); if (by + th > S->pb - 4) by = S->pb - 4 - th; by = std::max(by, S->pt + 4); }
        PNT pe; pe.h = (short)bx; pe.v = (short)by;
        const int r1 = createControl(kCtlEdit, "", ID_EDIT, BOX_W, pe, kParmNoLabel, BOX_H);
        PNT ps; ps.h = (short)bx; ps.v = (short)(by + BOX_H + 6);
        const int r2 = createControl(kCtlButton, "Save", ID_SAVE, 64, ps, kParmNoLabel);
        PNT pc2; pc2.h = (short)(bx + 72); pc2.v = ps.v;
        const int r3 = createControl(kCtlButton, "Cancel", ID_CANCEL, 64, pc2, kParmNoLabel);
        std::remove(S->guardPath.c_str());
        { char m[200]; std::snprintf(m, sizeof m, "createControl edit %d (type now %d) save %d cancel %d; RTX_OK = %d", r1, (int)getControlType(ID_EDIT), r2, r3, (int)RTX_OK); log(*S, m); }
        S->open = r1 == RTX_OK; S->ctlMade = (r1 == RTX_OK || r2 == RTX_OK || r3 == RTX_OK) ? 1 : 0;
        if (S->open) setControlTextSelection(ID_EDIT, 0, 0);
        else if (S->ctlMade) closeBox(*S, "edit box not made");   // (0.2.0) never leave buttons behind
        invalidateChart(false);
        return RTX_OK;
    } catch (...) {}
    return RTX_FAIL;
}

int JournalProbe::control(RTX_EVENT* ev) {
    if (!ev) return RTX_FAIL;
    JPState* S = slot_.get(this, false); if (!S || !S->keyed) return RTX_FAIL;
    try {
        const int id = ev->v.ctl.id;
        if (id == ID_EDIT) {
            static char buf[16384]; buf[0] = 0;
            const int r = getParameterText(ID_EDIT, buf, sizeof buf); buf[sizeof buf - 1] = 0;
            const std::string t = buf; const jpr::Stats st = jpr::stats(t);
            ++S->changes;
            const bool grew = t.size() > S->maxLen; if (grew) S->maxLen = t.size();
            if (S->changes <= 15 || (grew && t.size() % 50 == 0) || st.crlf + st.lf > 0) {
                char m[200]; std::snprintf(m, sizeof m, "edit change %d: read %d, %zu chars, %zu lines (crlf %zu lf %zu), %zu words", S->changes, r, st.chars, st.lines, st.crlf, st.lf, st.words);
                log(*S, m); }
            return RTX_OK;
        }
        if (id == ID_SAVE || id == ID_CANCEL) {
            if (!S->open || !S->closePending.empty()) return RTX_OK;   // (0.2.0) a second click before the box closed does nothing
            if (id == ID_SAVE) {
                static char buf[16384]; buf[0] = 0;
                const int r = getParameterText(ID_EDIT, buf, sizeof buf); buf[sizeof buf - 1] = 0;
                std::string t = buf; const jpr::Stats st = jpr::stats(t);
                char m[260]; std::snprintf(m, sizeof m, "SAVE: read %d, %zu chars, %zu lines (crlf %zu lf %zu), %zu words, longest seen while typing %zu", r, st.chars, st.lines, st.crlf, st.lf, st.words, S->maxLen);
                log(*S, m);
                log(*S, "first 80: " + jpr::escape(t.substr(0, 80)));
                if (t.size() > 80) log(*S, "last 80: " + jpr::escape(t.substr(t.size() - 80)));
                if (!t.empty()) {
                    jpr::Note n; n.dt = S->oDt; n.price = S->oPx; n.ct = (long long)std::time(nullptr); n.text = t.substr(0, jpr::MAX_TEXT);
                    merge(*S, &n, nullptr); S->show = (int)S->notes.size() - 1; }
            }
            S->closePending = id == ID_SAVE ? "Save" : "Cancel";   // (0.2.0) not inside the button's own click: on the next draw
            invalidateChart(false);
            return RTX_OK;
        }
    } catch (...) {}
    return RTX_FAIL;
}

int JournalProbe::keyboard(RTX_EVENT* ev) {
    if (!ev) return RTX_FAIL;
    JPState* S = slot_.get(this, false); if (!S || !S->keyed) return RTX_FAIL;
    try {
        ++S->keys;
        if (S->open && ev->v.chr.ch == 27) { S->closePending = "Esc"; invalidateChart(false); }   // (0.2.0) Esc closes the box (the key still goes to IRT)
        if (S->keys <= 40) { char m[120]; std::snprintf(m, sizeof m, "key event type %d ch %d shift %d ctrl %d (box open %d)", ev->type, (int)ev->v.chr.ch, (int)ev->v.chr.shift, (int)ev->v.chr.control, (int)S->open); log(*S, m); }
    } catch (...) {}
    return RTX_FAIL;   // never swallow a key: IRT keeps it
}

int JournalProbe::draw(void) { LSPERF_SCOPE(LSPERF_PLUGIN, "draw");
    JPState* S = slot_.get(this, false);
    if (!S || !S->keyed) return RTX_OK;
    try {
        settle(*S);
        RCT pane; pane.getPaneRect(false); S->pl = pane.left; S->pr = pane.right; S->pt = pane.top; S->pb = pane.bottom;
        S->mx.assign(S->notes.size(), -1); S->my.assign(S->notes.size(), -1);
        for (size_t k = 0; k < S->notes.size(); ++k) {
            const jpr::Note& n = S->notes[k]; const int b = barOf(*S, n.dt); if (b < 0) continue;
            PNT p; if (p.set(b, (float)n.price, kBarCenter) != RTX_OK) continue;
            if (p.h < pane.left || p.h > pane.right || p.v < pane.top || p.v > pane.bottom) continue;
            S->mx[k] = p.h; S->my[k] = p.v;
            setPen((COLOR)0x00000000, 1, P_SOLID);
            RCT q; q.set((short)(p.h - 5), (short)(p.v - 5), (short)(p.h + 6), (short)(p.v + 6)); q.draw(1, (COLOR)0x00101010, (COLOR)0x0042C5F5);   // gold square (BGR)
            if ((int)k != S->show) continue;
            const std::vector<std::string> L = jpr::wrap(n.text, (size_t)(TXT_W / 7), (size_t)MAX_LINES);
            const int h = (int)L.size() * LINE_H + 10;
            int x0 = p.h + 10, y0 = p.v - h / 2; if (x0 + TXT_W + 12 > pane.right) x0 = p.h - 10 - TXT_W - 12;
            if (y0 < pane.top + 2) y0 = pane.top + 2;
            if (y0 + h > pane.bottom - 2) y0 = pane.bottom - 2 - h;
            RCT bx; bx.set((short)x0, (short)y0, (short)(x0 + TXT_W + 12), (short)(y0 + h)); bx.draw(1, (COLOR)0x00707070, (COLOR)0x00151311);
            for (size_t i = 0; i < L.size(); ++i) { PNT t; t.h = (short)(x0 + 6); t.v = (short)(y0 + 5 + (int)i * LINE_H + 11); t.drawText(L[i].c_str(), -1, (COLOR)0x00ECE8E6, false); }
        }
    } catch (...) {}
    return RTX_OK;
}

extern "C" cppExtension* CreateExtension(void) {
    JournalProbe* p = new JournalProbe();
    p->setArrayCount(1);
    p->setFlags(POST_DRAWING | OVERLAY | NO_UI | INSTRUMENT_SCALE | TRACK_MOUSE);
    p->setDescription("LRA Journal Probe (test) - Ctrl+click a candle to type a note in IRT's edit box; Save keeps it on the chart. Logs what IRT supports to lsFlexLevels\\Journal\\probe.txt.");
    p->setVersion("0.2.0");   // = JPR_VERSION = jpr::VERSION (gex-build reads this literal)
    return p;
}
