// test_dealerprofile_3200.cpp -- 3.2.0 (2026-12-27): test_dealerprofile_3000.cpp with the exchange orders (8) and the session times (9).
// test_dealerprofile_2710.cpp -- 2.71.0 (2026-11-26, Rassul 2026-11-25 "hide the limit side on the right and keep the levels on the left displayed"): the LIQUIDITY
// column is not drawn; the published Levels width is the Key Levels column alone; the title "LP v2.71.0" sits at the top of the Key Levels column.
// The harness below is test_dealerprofile_2691.cpp's, unchanged; only main() is new.
// The harness below is test_dealerprofile_2680.cpp's, unchanged (real irtsdk.h, the SDK calls mocked in this file); only main() is new.
// Build (Linux, from plugin/): g++ -std=c++17 -g -fsanitize=address,undefined -w -DDP_LIMIT_NAME=1 -isystem <sdk include> -I. test_dealerprofile_2691.cpp -Wl,--unresolved-symbols=ignore-all -o t && ./t [ops-dump-file]
// test_dealerprofile_2680.cpp -- 2.68.0 (2026-11-20): LevelLiq.h on the level lines (logic in test_levelliq_100.cpp); this host suite = 2670's with the version + a LEVEL LIQ status check.
// test_dealerprofile_2670.cpp -- 2.67.0 (2026-11-20, Rassul 05:05 CT): ONE KING + its L / P marks (KingMark.h 1.0.0, TopBook 1.3.0, LimitFeed 1.2.0). Built on test_dealerprofile_2651.cpp:
// its scenes kept, the column expectations moved to one king (no ranks 2-6, no % on the king row); new scene K = the king / mark logic on the real feed code.
// Build (Linux, from plugin/): g++ -std=c++17 -g -fsanitize=address,undefined -Werror -Wall -Wextra -DDP_LIMIT_NAME=1 -I<sdk include> -I. test_dealerprofile_2670.cpp -Wl,--unresolved-symbols=ignore-all -o t && ./t
#include <chrono>
// test_dealerprofile_2651.cpp -- 2.65.1: PERFORMANCE FIX - the status files are no longer replaced on every draw (WriteGate min gap 5 s, XLINES counter per draw). Built on test_dealerprofile_2630.cpp (its 44 checks kept, the gap set to 0 for them).
// test_dealerprofile_2630.cpp -- 2.63.0: THE OWN ORDER FEED (LimitFeed.h): the top book without lsBookFlow. Built on test_dealerprofile_2620.cpp (its scenes run with the own feed off).
// test_dealerprofile_2620.cpp -- 2.62.0: Limit Profile only (compile with -DDP_LIMIT_NAME=1: header "LP v2.63.0"). Built on test_dealerprofile_2610.cpp.
#include <filesystem>
// test_dealerprofile_2610.cpp -- 2.61.0: the bright stretches are recorded (<MKT>-liqlines-<session>.csv). Built on test_dealerprofile_2600.cpp.
// test_dealerprofile_2600.cpp -- 2.60.0: LIQUIDITY ON THE LEVEL LINES (a level line is bright, 2 px, side colour, over the candles where a node carried its badge; no number). Built on test_dealerprofile_2590.cpp.
// test_dealerprofile_2590.cpp -- lsDealerProfile / lsLimitProfile 2.59.0 (2026-11-10): THE NODE PROFILE. The native top book (kind G) is drawn as nodes anchored at the
// column's outer edge pointing at price, text INSIDE from the tip ([level badge] lots  pct%  time [S20 / ? / EXIT]), rank outside with no box, a level within
// 1 ATR names the largest node only, the nodes change once a minute (at once on a touch / cold book). Built on test_dealerprofile_2560.cpp (its checks kept).
// (2.52.0 update: the liquidity rank box at the row FRONT - two checks follow DP_LIQ_RANK_FRONT; the version / HELD checks were already failing before 2.52.0)
// test_dealerprofile_2560.cpp -- lsDealerProfile 2.56.0: the ENT / EXIT tags on the Key Levels rows (EntryBadge.h, lsBreakout fact kind E): an ES Pdoc
// label draws "ENT Pdoc" on a PB POC row INSIDE the Key Levels column (no new column, nothing on the price area), status ENTRY_BADGE; a Pb gets
// no tag; no E producer -> no tag. Built on test_dealerprofile_2550.cpp -- lsDealerProfile 2.55.0 ("NN% real" on the rows when the model is LIVE) + 2.54.0: the NATIVE TOP BOOK (SignalBoard kind G from lsBookFlow 1.37.0) in the Liquidity column; harness from test_dealerprofile_2400.cpp
// (was) test_dealerprofile_2400.cpp -- lsDealerProfile 2.40.0 (2026-11-01, Rassul 09:49-10:21 CT, mockup lp_proposal.html) through the REAL DealerProfile.cpp:
// the Liquidity column = the WHOLE BOOK (B code 4 from lsLiquidityProfile 0.70.0): top 5 + level-linked nodes >= 50% of the king with their real
// ranks (6, 7, ...) and the level names; "lots  pct%" = % of the king; K box on the king; no STAYS / GONE tags; the Key Levels column on the RIGHT,
// just left of the Liquidity column (one published Levels width), badges left-justified, no odds %, no rank chips; the left keep-out cleared.
// Build (Linux, from plugin/): g++ -std=c++17 -g -fsanitize=address,undefined -I<sdk include> -I. test_dealerprofile_2400.cpp -Wl,--unresolved-symbols=ignore-all -o t && ./t
// The mocked host below is test_dealerprofile_2390.cpp's (unchanged).
// test_dealerprofile_290.cpp -- Dealer Profile 2.9.0 (Rassul approved 2026-10-13 18:05): the SDK-free logic (DealerProfileAuditLogic.h)
// and the REAL DealerProfile.cpp draw() on a mocked host (irtsdk_host: real irtsdk.h, the drawing calls recorded), fed with the
// real ES files of 13 Oct (tests_dp290/: LRA-Dealer-ES.csv = bridge file 2.4 on the 13 Oct tables, MenthorQLevels.csv, key levels,
// the 3-min bars cut at 2:57 PM CT).
// Build (Linux, from plugin/):
//   g++ -std=c++17 -g -fsanitize=address,undefined -I<sdk include> -I. test_dealerprofile_290.cpp -Wl,--unresolved-symbols=ignore-all -o t
//   ./t                      the checks
//   ./t ops.txt [dir] [HH:MM] [mouse strike]   also dump every draw call for the PNG render check (render_check.py)
#include "DealerRead_test_linux_sdk_compat.h"
#include <ctime>
#include <cstring>
#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif
static inline int localtime_s(struct tm* r, const time_t* t) { return localtime_r(t, r) ? 0 : 1; }
static inline int strncat_s(char* d, size_t n, const char* s, size_t) { size_t l = strlen(d); if (l + 1 >= n) return 0; strncat(d, s, n - l - 1); return 0; }
static inline int strncpy_s(char* d, size_t n, const char* s, size_t) { if (!n) return 1; strncpy(d, s, n - 1); d[n - 1] = 0; return 0; }
#include <sstream>
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <deque>
#include <memory>
#include <algorithm>
#include <cmath>
#define private public
#define protected public
#include "DealerProfile.cpp"
#include <dirent.h>
#undef private
#undef protected
#include <cstdio>
#include <sys/stat.h>

static int FAILS = 0, PASSES = 0;
static void check(bool c, const std::string& m) { if (c) ++PASSES; else { ++FAILS; std::printf("FAIL %s\n", m.c_str()); } }

// ------------------------------------------------------------------------------------------------ the mocked host (records draws)
struct Chart { std::string root, sym; int spb = 180; void* user = nullptr;
               std::vector<unsigned long> dt; std::vector<float> o, h, l, c; std::vector<unsigned long> v; };
static Chart* CUR = nullptr;
static float PTOP = 7935.0f, PBOT = 7795.0f; static const int PH = 820;
static short yOfP(float p) { return (short)std::max(-32000L, std::min(32000L, std::lround((PTOP - p) * PH / (PTOP - PBOT)))); }
static float pOfY(int y) { return PTOP - (float)y * (PTOP - PBOT) / PH; }
static const int X0 = 200, PPB = 5;
static RTDATE NOW = 0;
static COLOR pen = 0, ink = 0, brush = 0; static int penW = 1; static int curFont = 10; static bool curBold = false;
static short posH = 0, posV = 0;
static int penStyle = 0;
struct Op { std::string kind; int l, t, r, b; unsigned long col, col2; int font; bool bold; std::string text; int style; };
static std::vector<Op> OPS;
#include "tests_dp290/dp_widths.h"   // Liberation Sans advance widths (Helvetica metrics), 6-14 pt - the render check's font
static int tw(const char* s) { int pt = curFont < 6 ? 6 : curFont > 14 ? 14 : curFont; int w = 0;
    for (const unsigned char* p = (const unsigned char*)s; *p; ++p) w += (*p >= 32 && *p < 127) ? DP_W[curBold ? 1 : 0][pt - 6][*p - 32] : pt / 2; return w; }
void* dp_test_cursor_wnd = nullptr;

cppExtension::cppExtension() {}
cppExtension::~cppExtension() {}
long cppExtension::getBarCount(void) { return (long)CUR->dt.size(); }
char* cppExtension::getSymbol(void) { return (char*)CUR->sym.c_str(); }
int cppExtension::getSecondsPerBar(void) { return CUR->spb; }
static long long GLT_CALLS = 0, PNT_SETS = 0;   // (2640) the SDK calls a draw makes
struct tm* cppExtension::getLocaltime(RTDATE d, struct tm* p) { ++GLT_CALLS; time_t t = (time_t)d; gmtime_r(&t, p); return p; }
void* cppExtension::getUserData(void) { return CUR->user; }
void cppExtension::setUserData(void* p) { CUR->user = p; }
cppExtension::RTARRAY::RTARRAY(fARRAY f) : tempFloat(0), bFreeTempArray(0), pArray(&tempArray), fArray(f), count(0)
{
    tempArray.data = nullptr; tempArray.size = 0; tempArray.width = 0; tempArray.element = 0;
    std::vector<float>* src = f == barOpen ? &CUR->o : f == barHigh ? &CUR->h : f == barLow ? &CUR->l : f == barClose ? &CUR->c : nullptr;
    if (src) { tempArray.data = src->data(); count = (long)src->size(); tempArray.size = count; }
}
cppExtension::RTARRAY::~RTARRAY() {}
float& cppExtension::RTARRAY::operator[](int i) { if (i >= 0 && i < count && pArray->data) return pArray->data[i]; return tempFloat; }
cppExtension::RTARRAYI::RTARRAYI(iARRAY a) : tempULong(0), pArray(&tempArrayI), iArray(a), count(0)
{
    tempArrayI.data = nullptr; tempArrayI.size = 0;
    std::vector<unsigned long>* src = a == barDateTime ? &CUR->dt : a == barVolume ? &CUR->v : nullptr;
    if (src) { tempArrayI.data = src->data(); count = (long)src->size(); }
}
cppExtension::RTARRAYI::~RTARRAYI() {}
unsigned long& cppExtension::RTARRAYI::operator[](int i) { if (i >= 0 && i < count) return pArray->data[i]; return tempULong; }
RTX_RESULT cppExtension::RTARRAY::getChartIndicator(const char*, int, int) { return RTX_FAIL; }
RTX_RESULT cppExtension::RTARRAY::getCustomIndicator(char*, int, RTBOOL, const char*, int) { return RTX_FAIL; }
cppExtension::FONT::FONT(FONT_ID i, short s, FONT_STYLE st) : id(i), size(s), style(st) {}
char* cppExtension::getRootSymbol(char* b, const char*) { if (b) { strcpy(b, CUR->root.c_str()); return b; } return (char*)CUR->root.c_str(); }
static std::string PERIOD = "3 Minutes";
char* cppExtension::getPeriodicityLabel(void) { return (char*)PERIOD.c_str(); }
RTX_RESULT cppExtension::getVisibleBars(int* s, int* e) { *s = 0; *e = (int)CUR->dt.size() - 1; return RTX_OK; }
void cppExtension::setPen(COLOR c, short w, PEN_STYLE st) { pen = c; penW = w; penStyle = (int)st; }
void cppExtension::setTextColor(COLOR c) { ink = c; }
RTX_RESULT cppExtension::setFont(FONT& f) { curFont = f.size; curBold = f.style == BOLD; return RTX_OK; }
int cppExtension::getTextWidth(const char* s, int) { return tw(s); }
void cppExtension::getFontMetrics(int* lead, int* asc, int* desc) { *lead = 0; *asc = (int)std::lround(curFont * 4.0 / 3 * 0.905); *desc = (int)std::lround(curFont * 4.0 / 3 * 0.212); }
double cppExtension::getTickIncrement(const char*) { return 0.25; }
RTDATE cppExtension::currentDate(void) { return NOW; }
static int MOCK_LIST_GET[32] = { -1 };
int cppExtension::getListIndex(int i) { return i >= 0 && i < 32 ? MOCK_LIST_GET[i] : -1; }
RTX_RESULT cppExtension::invalidateChart(RTBOOL) { return RTX_OK; }
cppExtension::CBRUSH::CBRUSH(COLOR c, BRUSH_STYLE s) : color(c), style(s) {}
void cppExtension::CBRUSH::set() { brush = color; }
static int PW = 1600;   // (2110) the pane width, changed per test
void cppExtension::RCT::getPaneRect(RTBOOL) { left = 0; top = 0; right = (short)PW; bottom = PH; }
void cppExtension::RCT::getScaleRect(void) { left = (short)PW; top = 0; right = (short)(PW + 60); bottom = PH; }
void cppExtension::RCT::set(short l, short t, short r, short b) { left = l; top = t; right = r; bottom = b; }
void cppExtension::RCT::draw(short w, COLOR border, COLOR fill, DRAWTYPE, BRUSH_STYLE bs) { OPS.push_back(Op{"box", left, top, right, bottom, fill & 0xFFFFFF, border & 0xFFFFFF, w, false, "", (int)bs}); }
void cppExtension::RCT::drawRounded(int, int) { OPS.push_back(Op{"rbox", left, top, right, bottom, brush & 0xFFFFFF, pen & 0xFFFFFF, penW, false, "", penStyle}); }
void cppExtension::RCT::drawText(const char* t, RTBOOL ctr, RTBOOL rj) {   // (2.52.1) the centred flag honoured (rank text drawn centred)
    const int w = tw(t); const int l = ctr ? (left + right) / 2 - w / 2 : rj ? right - w : left;
    OPS.push_back(Op{"text", l, top, l + w, bottom, ink & 0xFFFFFF, 0, curFont, curBold, t, 0}); }
RTX_RESULT cppExtension::PNT::set(int bar, float price, BAR_POSITION) { ++PNT_SETS; h = (short)(X0 + PPB * bar); v = yOfP(price); return RTX_OK; }
void cppExtension::PNT::setDrawPosition() { posH = h; posV = v; }
void cppExtension::PNT::drawLineTo() { OPS.push_back(Op{"line", posH, posV, h, v, pen & 0xFFFFFF, 0, penW, false, "", penStyle}); posH = h; posV = v; }
void cppExtension::PNT::drawText(const char* s, int, COLOR, RTBOOL) { const int w = tw(s); OPS.push_back(Op{"text", h, v - curFont, h + w, v, ink & 0xFFFFFF, 0, curFont, curBold, s, 0}); }

#include "tests_dp290/dp_mock_cols.h"   // (CR5200) the 2.11.0 SDK calls (chart options, dialog setters)
// (2110) setup()'s parameter calls: the rows are recorded so the test knows each control's index (PX.*)
static std::vector<std::string> PARAMS;
void cppExtension::setParameterDialogHeight(int, int) {}
RTX_RESULT cppExtension::setParameterVersion(unsigned) { return RTX_OK; }
RTX_RESULT cppExtension::setBoolParameter(const char* n, RTBOOL b, short) { MOCK_CHK[PARAMS.size()] = b != 0; PARAMS.push_back(n); return RTX_OK; }
RTX_RESULT cppExtension::setIntegerParameter(const char* n, int v, short, short) { MOCK_INT[PARAMS.size()] = v; PARAMS.push_back(n); return RTX_OK; }
RTX_RESULT cppExtension::setListParameter(const char* n, short d, const char*, short, short) { MOCK_LIST[PARAMS.size()] = d; PARAMS.push_back(n); return RTX_OK; }
RTX_RESULT cppExtension::setStringParameter(const char* n, const char* d, size_t, short, short) { MOCK_TXT[PARAMS.size()] = d ? d : ""; PARAMS.push_back(n); return RTX_OK; }
// (2.20.0) the queue meter rows: a float (Reach) and three colours - mocked so setup() registers every row (a missing mock = a NULL call)
static double MOCK_FLT[32]; static unsigned long MOCK_COL[32];
RTX_RESULT cppExtension::setFloatParameter(const char* n, float f, short, short) { MOCK_FLT[PARAMS.size() % 32] = f; PARAMS.push_back(n); return RTX_OK; }
RTX_RESULT cppExtension::setColorParameter(const char* n, COLOR c, short, short) { MOCK_COL[PARAMS.size() % 32] = c; PARAMS.push_back(n); return RTX_OK; }
float cppExtension::getFloatValue(int i) { return i >= 0 && i < 32 ? (float)MOCK_FLT[i] : 0.0f; }
void cppExtension::setFloatValue(int i, float f) { if (i >= 0 && i < 32) MOCK_FLT[i] = f; }
COLOR cppExtension::getParameterColor(int i) { return i >= 0 && i < 32 ? (COLOR)MOCK_COL[i] : 0; }
RTX_RESULT cppExtension::setParameterColor(int i, COLOR c) { if (i >= 0 && i < 32) MOCK_COL[i] = c; return RTX_OK; }
int cppExtension::getParameterCount(void) { return (int)PARAMS.size(); }   // (2.17.1) SettingsHost.h registers by the count
RTX_RESULT cppExtension::enableParameter(int, RTBOOL) { return RTX_OK; }
static std::string UP;
static std::string fl(const char* name) { return UP + "\\InvestorRT\\rtx\\lsFlexLevels\\" + name; }
static std::string slurp(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static void put(const char* name, const std::string& body) { std::ofstream f(fl(name).c_str(), std::ios::binary); f << body; f.close();
    // (2.17.1) the plugin reads DealerProfile.settings-<MKT>.txt (keyed) and migrates the old file once: a test that writes the OLD file
    // starts from it again (as a first start after the upgrade)
    if (std::string(name) == "DealerProfile.settings.txt") for (const char* m : { "ES", "NQ", "CL", "GC", "HG", "NG", "EU" }) std::remove(fl((std::string("DealerProfile.settings-") + m + ".txt").c_str()).c_str()); }
static std::string keyedES() { return slurp(fl("DealerProfile.settings-ES.txt")); }   // (2.17.1) the market's keyed settings file
static const std::string D = "tests_dp290";

#include "tests_dp290/dp_mock_vap.h"
static Chart loadBars(const char* cut, const std::string& root = "ES", const std::string& sym = "ESZ6", float shift = 0)
{
    Chart a; a.root = root; a.sym = sym;
    std::istringstream in(slurp(D + "/LRA-IRT-Bars-ES.csv")); std::string ln; std::getline(in, ln);
    while (std::getline(in, ln)) { std::vector<std::string> c = dl::split(ln, '|'); if (c.size() < 6) continue;
        if (c[0].substr(11, 5) > std::string(cut)) break;
        struct tm t; memset(&t, 0, sizeof(t)); strptime(c[0].c_str(), "%Y-%m-%d %H:%M:%S", &t); time_t u = timegm(&t);
        a.dt.push_back((unsigned long)u); a.o.push_back(std::stof(c[1]) + shift); a.h.push_back(std::stof(c[2]) + shift); a.l.push_back(std::stof(c[3]) + shift); a.c.push_back(std::stof(c[4]) + shift); a.v.push_back(std::stoul(c[5])); }
    return a;
}
static void prime(DealerProfile& X, Chart& a, const std::string& mkt, const std::vector<klv::Merged>* levels = nullptr)
{
    CUR = &a; X.loadHostState(true);   // (esrevC) since 2.81.0 only calc / preCalc create the per-chart state - as IRT, create it before the first draw
    DealerProfile::KLC K; K.n = (long)a.dt.size(); K.lastT = (long long)a.dt.back(); K.at = time(nullptr);
    if (levels) K.v = *levels;
    else { std::istringstream in(slurp(D + "/LRA-KeyLevels-ES.csv")); std::string ln;
        while (std::getline(in, ln)) { std::vector<std::string> c = dl::split(ln, '|'); if (c.size() >= 4 && c[0] == "L") K.v.push_back(klv::Merged{ c[1], std::stod(c[2]), c[3] == "1" }); } }
    X.klc[mkt] = K; X.saveHostState();
}
static std::vector<Op> drawOn(DealerProfile& X, Chart& a, const std::string& label)
{
    CUR = &a; MOCK_CHART = label; NOW = a.dt.back() + 180; OPS.clear(); X.draw(); return OPS;
}
static DealerProfile::ColsState colsOf(DealerProfile& X, Chart& a) { CUR = &a; X.loadHostState(); DealerProfile::ColsState c = X.cs; return c; }
static bool inBox(const Op& q, const bp::Box& b) { return q.l >= b.l && q.r <= b.r; }
static bool hasText(const std::vector<Op>& O, const std::string& s) { for (auto& q : O) if (q.kind == "text" && q.text == s) return true; return false; }
static int countPrefix(const std::vector<Op>& O, const std::string& s) { int n = 0; for (auto& q : O) if (q.kind == "text" && q.text.rfind(s, 0) == 0) ++n; return n; }
static void dealerFile(bool fresh)
{
    std::string d = slurp(D + "/LRA-Dealer-ES.csv");
    if (fresh) { size_t p = d.find("BOOKASOF|17700"); if (p != std::string::npos) d.replace(p, 14, "BOOKASOF|53700"); }
    put("LRA-Dealer-ES.csv", d);
}
static void settingsRow(const std::string& key, int dealerW, int levelsW, int liq, int font = 10)
{
    std::map<std::string, std::string> rows;
    { std::istringstream in(slurp(fl("DealerProfile.settings.txt"))); std::string ln; while (std::getline(in, ln)) { size_t p = ln.find('|'); if (p != std::string::npos) rows[ln.substr(0, p)] = ln; } }
    rows[key] = key + "|0|" + std::to_string(dealerW) + "|" + std::to_string(font) + "|0|1|1|1|0|cob_bull,cob_bear|c2|" + std::to_string(levelsW) + "|9|" + std::to_string(liq);
    std::string body; for (auto& kv : rows) body += kv.second + "\n";
    put("DealerProfile.settings.txt", body);
}
// every Dealer Profile op right of the price area must sit in the Levels or the Dealer column (level LINES run across: allowed),
// nothing in the Delta column; returns the count of offenders
static int strays(const std::vector<Op>& O, const DealerProfile::ColsState& c, std::string* first = nullptr)
{
    int n = 0;
    for (const Op& q : O) {
        if (q.kind == "line") continue;
        if (q.r <= c.lay.priceRight) continue;
        if (q.l >= c.lay.priceRight && (inBox(q, c.lay.levels) || inBox(q, c.lay.dealer))) continue;
        ++n; if (first && first->empty()) *first = q.kind + " " + q.text + " " + std::to_string(q.l) + "-" + std::to_string(q.r);
    }
    return n;
}
static int badgeOverlaps(const std::vector<Op>& O, const bp::Box& col, int* count = nullptr)
{
    std::vector<Op> b; for (const Op& q : O) if (q.kind == "box" && q.l == col.l + 2 && q.r <= col.r) b.push_back(q);   // the name blocks (2 px from the column edge)
    if (count) *count = (int)b.size();
    int ov = 0; for (size_t i = 0; i < b.size(); ++i) for (size_t j = i + 1; j < b.size(); ++j) if (b[i].t < b[j].b && b[j].t < b[i].b) ++ov;
    return ov;
}
static void liqFile(const std::string& rows, long long ageS = 0)
{
    put("LRA-LiqLevels-ES.csv", "LIQL,1," + std::to_string((long long)time(nullptr) - ageS) + ",0.25,2.5,2.1,4\n" + rows);
}
static void reloadLiq(DealerProfile& X, Chart& a) { CUR = &a; X.loadHostState(); X.cs.liqLChecked = -1; X.cs.liqLStamp = -2; X.saveHostState(); }

static const char* DUMP = nullptr;   // argv[1]: the liquidity scene's draw calls for the render check (render_cols.py)
static void dump(const std::vector<Op>& R, const Chart& a, const DealerProfile::ColsState& c)
{
    FILE* f = std::fopen(DUMP, "w"); if (!f) return;
    std::fprintf(f, "pane|0|0|%d|%d|%d\n", PW, PH, PW + 60);
    std::fprintf(f, "cols|%d|%d|%d|%d|%d|%d|%d\n", c.lay.priceRight, c.lay.levels.l, c.lay.levels.r, c.lay.delta.l, c.lay.delta.r, c.lay.dealer.l, c.lay.dealer.r);
    for (size_t i = 0; i < a.dt.size(); i++) std::fprintf(f, "bar|%d|%d|%d|%d|%d\n", X0 + PPB * (int)i, yOfP(a.o[i]), yOfP(a.h[i]), yOfP(a.l[i]), yOfP(a.c[i]));
    for (int p = 7800; p <= 7930; p += 10) std::fprintf(f, "tick|%d|%d\n", yOfP((float)p), p);
    for (const Op& q : R) {
        if (q.kind == "text") std::fprintf(f, "text|%d|%d|%d|%d|%06lx|%d|%d|%s\n", q.l, q.t, q.r, q.b, q.col, q.font, q.bold ? 1 : 0, q.text.c_str());
        else if (q.kind == "line") std::fprintf(f, "line|%d|%d|%d|%d|%06lx|%d\n", q.l, q.t, q.r, q.b, q.col, q.font);
        else std::fprintf(f, "%s|%d|%d|%d|%d|%06lx|%06lx|%d\n", q.kind.c_str(), q.l, q.t, q.r, q.b, q.col, q.col2, q.font);
    }
    std::fclose(f);
}
static std::string badgeFile(const std::string& mkt, int hod1, int lod1)
{
    std::string s = "VERSION,1\nMARKET," + mkt + "\nBUILT,2026-10-21\nZONE_ADR,0.25\nDAYS,2025-05-27,2026-10-20\n# L,name,side,n1,pct1,rnd1,n2,pct2,rnd2,beats\n";
    for (const char* n : { "PWL", "PFL", "PDL", "PDH", "PFH", "PWH", "CR0", "HVL", "PS0", "CR", "PS" }) {
        s += std::string("L,") + n + ",HOD,150," + std::to_string(hod1) + ",9,320,40,30," + (std::string(n) == "PWH" ? "3" : "0") + "\n";
        s += std::string("L,") + n + ",LOD,150," + std::to_string(lod1) + ",9,320,41,30," + (std::string(n) == "PDL" ? "1" : "0") + "\n";
    }
    return s;
}
static bool isPct(const std::string& t) { return t.find("%  /  ") != std::string::npos; }
// (2.63.0) the mocked order feed: one queue; the constructor subscribes, the destructor is counted
static std::vector<DEPTH_ORDER> MBOQ; static size_t MBOI = 0; static int MBO_OPEN = 0, MBO_CLOSE = 0; static long long TCLK = 0;
cppExtension::DEPTH_BY_ORDER::DEPTH_BY_ORDER(const char* t) { index = 0; bDboSubscribed = 1; std::memset(symbol, 0, sizeof symbol); if (t) std::strncpy(symbol, t, sizeof symbol - 1); std::memset(&dbo, 0, sizeof dbo); ++MBO_OPEN; }
cppExtension::DEPTH_BY_ORDER::~DEPTH_BY_ORDER() { ++MBO_CLOSE; }
RTX_RESULT cppExtension::DEPTH_BY_ORDER::getNext(void) { if (MBOI >= MBOQ.size()) return RTX_FAIL; dbo = MBOQ[MBOI++]; return RTX_OK; }
static void mbo(int action, bool bid, double px, unsigned long sz, int oid) { DEPTH_ORDER o; std::memset(&o, 0, sizeof o); o.action = (unsigned char)action; o.buySell = bid ? 1 : 0; o.price = (float)px; o.size = sz; o.orderID = oid; MBOQ.push_back(o); }
// ---- 2.69.1: the R / S colour of a level line ----
static const Op* longLineAt(const std::vector<Op>& O, int y, int keysL)
{
    for (const Op& q : O) if (q.kind == "line" && q.t == y && q.b == y && q.l <= 2 && q.r == keysL - 1) return &q;   // from the pane's left edge to the Key Levels column
    return nullptr;
}
static const Op* textOp(const std::vector<Op>& O, const std::string& s) { for (const Op& q : O) if (q.kind == "text" && q.text == s) return &q; return nullptr; }
// the filled badge box under a name: the smallest box that holds the text's left end
static const Op* badgeOf(const std::vector<Op>& O, const Op& t)
{
    const Op* best = nullptr;
    for (const Op& z : O) if (z.kind == "box" && z.l <= t.l && z.r >= t.r && z.t <= t.t + 8 && z.b >= t.b - 2 && z.col != 0x000B0F19) { if (!best || z.r - z.l < best->r - best->l) best = &z; }
    return best;
}
static unsigned long c24(COLOR c) { return (unsigned long)c & 0xFFFFFF; }
// ================================================================================================================================================
// test_dealerprofile_2980.cpp -- Limit Profile 2.98.0 (2026-12-21, Rassul "this looks correct ... build"): THE LEVELS PROFILE through the REAL
// DealerProfile.cpp (harness above = test_dealerprofile_2940.cpp's, unchanged). The 13 Oct ES chart (last 7853.25) with a MenthorQ grid
// appended to its dealer file (OVK / OVH / OVP / OVOP / OVOC, 14:55): a put wall at 7835 under PFL/PDL/S1, a call wall at 7880 at PFH, new calls
// (V>OI) at 7865 by PDH/R2. Checks: the column draws the header + strike rows + PS / CR + names inside the Key Levels column; no overlap;
// a stale grid / a narrow column falls back to the 2.97.0 badges; two charts in one DLL; destroy.
// Build (Linux, from plugin/): g++ -std=c++17 -O0 -fsanitize=address,undefined -w -DDP_LIMIT_NAME=1 -isystem <sdk include> -I. test_dealerprofile_2980.cpp -Wl,--unresolved-symbols=ignore-all -o t && ./t
static long long steadyMs() { return (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static bool slotOf(const char* pre, const Chart& a, int& l, int& r) {
    std::string v; l = r = -1; if (!bb::bbGet(bb::key(pre, a.sym, a.spb, MOCK_CHART), v) || v.empty()) return false;
    bb::Rect R; if (!bb::decBanner(v, -1, R)) return false; l = R.l; r = R.r; return true; }
static void postW(const char* pre, const Chart& a, int w) { bb::bbSet(bb::key(pre, a.sym, a.spb, MOCK_CHART), w > 0 ? std::to_string(steadyMs()) + "|" + std::to_string(w) : std::string()); }
static std::string gridRows(const char* date, int sod)
{
    std::string k, h, p, op, oc;
    for (int s = 7790; s <= 7940; s += 5) {
        double putOI = 200, putV = 300, callOI = 200, callV = 300;
        if (s == 7835) { putOI = 15000; putV = 4000; }
        if (s == 7880) { callOI = 9000; callV = 3000; }
        if (s == 7865) { callV = 2000; }
        auto add = [](std::string& a, double v) { if (!a.empty()) a += ","; a += std::to_string((long long)v); };
        if (!k.empty()) k += ","; k += std::to_string(s);
        add(h, putV + callV); add(p, putV); add(op, putOI); add(oc, callOI);
    }
    const std::string hd = std::to_string(sod) + "|" + date + "|";
    return "OVK|" + k + "\nOVH|" + hd + h + "\nOVP|" + hd + p + "\nOVOP|" + hd + op + "\nOVOC|" + hd + oc + "\n";
}
static void dealerWithGrid(const char* date, int sod) { std::string d = slurp(D + "/LRA-Dealer-ES.csv"); size_t q = d.find("BOOKASOF|17700"); if (q != std::string::npos) d.replace(q, 14, "BOOKASOF|53700");
    if (!d.empty() && d.back() != '\n') d += "\n"; put("LRA-Dealer-ES.csv", d + gridRows(date, sod)); }
static std::string statusLine(const std::string& key) { const std::string s = slurp(fl("DealerProfile.status-ES-180.txt")); const size_t a = s.find("\n" + key + ","); if (a == std::string::npos) return ""; const size_t b = s.find('\n', a + 1); return s.substr(a + 1, b - a - 1); }
int main(int argc, char** argv)
{
    (void)argc; (void)argv; (void)&dump; (void)&badgeFile; (void)&isPct; (void)&inBox; (void)&hasText; (void)&countPrefix; (void)&keyedES; (void)&badgeOf; (void)&c24; (void)&longLineAt; (void)&textOp; (void)&strays; (void)&badgeOverlaps;
    setenv("TZ", "UTC", 1); tzset();
    char tmpl[] = "/tmp/dp2980XXXXXX"; char* dir = mkdtemp(tmpl); if (!dir) return 2;
    UP = std::string(dir) + "/u"; setenv("USERPROFILE", UP.c_str(), 1);
    { std::string d = UP; mkdir(d.c_str(), 0700); }
    for (const char* n : { "MenthorQLevels.csv", "LRA-Levels-ES.csv", "LRA-Touch-ES.csv" }) put(n, slurp(D + "/" + n));
    {   const std::string src = slurp("DealerProfile.cpp"), lp = slurp("LimitProfile.cpp"); const std::string sv = std::string("p->setVersion(\"") + DP_VERSION + "\")";
        check(src.find(sv) != std::string::npos && lp.find(sv) != std::string::npos && std::string(dprset::PLUGIN_VERSION) == std::string(DP_VERSION) && std::string(DP_VERSION) == "3.2.0", std::string("versions agree: ") + DP_VERSION); }
    dpGHoldSec() = 0; dpaudit::statusMinGapSec() = 0;
    std::vector<klv::Merged> lv;
    lv.push_back(klv::Merged{ "PWL", 7760.25, false }); lv.push_back(klv::Merged{ "PFL/PDL/S1", 7834.5, false }); lv.push_back(klv::Merged{ "PDH/R2", 7863.25, false });
    lv.push_back(klv::Merged{ "PFH", 7880.0, false }); lv.push_back(klv::Merged{ "PWH", 7897.5, false });
    Chart a = loadBars("14:57"); MOCK_CHART = "ES 3m #S";
    // ---- 1. a fresh grid (14:55, the chart's clock 15:00): the Levels Profile
    {   PW = 2400; dealerWithGrid("2026-10-13", 53700); DealerProfile X; prime(X, a, "ES", &lv);
        postW("LRA_LCW_", a, 112);
        drawOn(X, a, MOCK_CHART); std::vector<Op> O = drawOn(X, a, MOCK_CHART);
        const DealerProfile::ColsState c = colsOf(X, a); const int kL = c.keysL, kR = c.keysL + c.keysW;
        const std::string st = statusLine("LEVELS_PROFILE");
        std::printf("  keys [%d,%d) w %d | %s\n", kL, kR, c.keysW, st.c_str());
        check(c.keysW == DP_KEYS_RW && DP_KEYS_RW == 194, "(3.1.0) the Key Levels column is 194 px (" + std::to_string(c.keysW) + ")");
        { int cl, cr; check(slotOf("LRA_LCR_", a, cl, cr) && cr - cl == 112 && cr <= kL, "the 112 px Liquidity column slot sits left of it"); }
        check(c.lvpOn && st.find(",drawn,ok,") != std::string::npos, "status LEVELS_PROFILE: drawn, ok");
        const Op* hd = textOp(O, "Levels"); const Op* sub = textOp(O, "MenthorQ 2:55 PM");
        check(hd && sub && hd->l >= kL && hd->r <= kR && sub->l >= kL && sub->r <= kR, "header: Levels + MenthorQ 2:55 PM inside the column");
        check(c.lvpRows >= 20 && c.lvpPs >= 1 && c.lvpCr >= 1, "strike rows on screen, a PS and a CR (" + std::to_string(c.lvpRows) + " rows, PS " + std::to_string(c.lvpPs) + ", CR " + std::to_string(c.lvpCr) + ")");
        const Op* ps = nullptr; const Op* cr = nullptr; for (const Op& q : O) { if (q.kind == "text" && q.text == "PS" && q.l >= kL) ps = &q; if (q.kind == "text" && q.text == "CR" && q.l >= kL) cr = &q; }
        check(ps && std::abs((ps->t + ps->b) / 2 - yOfP(7835.0f)) <= 8, "PS on the 7835 strike row (the put wall under PFL/PDL/S1)");
        check(cr && (std::abs((cr->t + cr->b) / 2 - yOfP(7880.0f)) <= 8 || std::abs((cr->t + cr->b) / 2 - yOfP(7865.0f)) <= 8), "CR on a call-wall row");
        int voi = 0; for (const Op& q : O) if (q.kind == "text" && q.text == "V>OI" && q.l >= kL) ++voi;   // (2026-12-22 15:58) no longer drawn
        check(voi == 0 && c.lvpMv >= 1 && c.lvpMoi >= 1, "mV / mOI drawn, no V>OI (" + std::to_string(voi) + ")");
        int outside = 0; std::string first; for (const Op& q : O) { if (q.kind == "line") continue; if (q.l >= kL - 1 && q.r > kR + 1 && q.l < kR + 60) { ++outside; if (first.empty()) first = q.kind + " " + q.text; } }
        check(outside == 0, "nothing of the column past its right edge (" + first + ")");
        // the name badges: the column's chips, never overlapping
        std::vector<Op> chips; for (const Op& q : O) if ((q.kind == "box") && q.l >= kL + 3 && q.r <= kL + 100 && q.b - q.t <= 20 && q.t > 60) chips.push_back(q);
        int ov = 0; for (size_t i = 0; i < chips.size(); ++i) for (size_t j = i + 1; j < chips.size(); ++j) if (chips[i].l < chips[j].r && chips[j].l < chips[i].r && chips[i].t < chips[j].b && chips[j].t < chips[i].b) ++ov;
        check(!chips.empty() && ov == 0, "name badges in the names area, none overlapping (" + std::to_string(chips.size()) + ")");
        check(countPrefix(O, "PFL") + countPrefix(O, "PDL") >= 1 && countPrefix(O, "PFH") >= 1, "the key level names are drawn");
        bool priceTxt = false; for (const Op& q : O) if (q.kind == "text" && q.l >= kL && q.r <= kR && (q.text == "7,880.00" || q.text == "7880.00")) priceTxt = true;
        check(!priceTxt, "no level price badge in the Levels Profile (the price axis)");
        const size_t n1 = O.size(); std::vector<Op> O3 = drawOn(X, a, MOCK_CHART); check(O3.size() == n1, "a second draw draws the same (" + std::to_string(n1) + " / " + std::to_string(O3.size()) + ")");
        // header B: the strongest PS / CR on screen with the distance from price
        check(countPrefix(O, "PS ") == 1 && countPrefix(O, "CR ") == 1, "(2.99.0) the read on top: one PS line and one CR line");
        for (const Op& q : O) if (q.kind == "text" && q.l >= kL && (q.text.rfind("PS ", 0) == 0 || q.text.rfind("CR ", 0) == 0)) std::printf("  read: %s\n", q.text.c_str());
        {   int np = 0, nc = 0; for (const Op& q : O) if (q.kind == "text" && q.l >= kL) { np += q.text == "PS"; nc += q.text == "CR"; }
            check(np <= 1 && nc <= 1 && np == c.lvpPs && nc == c.lvpCr, "(2.99.0) at most one PS and one CR badge (" + std::to_string(np) + " / " + std::to_string(nc) + ")"); }
        std::printf("  %s\n", statusLine("KEY_OPT").c_str());
        // ---- 2. (review 1.4) the grid goes stale (3 days old): the profile stays, amber dot, no PS / CR
        dealerWithGrid("2026-10-10", 53700); CUR = &a; X.loadHostState(); X.loadedPath.clear(); X.saveHostState();
        drawOn(X, a, MOCK_CHART); O = drawOn(X, a, MOCK_CHART);
        const DealerProfile::ColsState c2 = colsOf(X, a);
        bool amber = false; for (const Op& q : O) if (q.kind == "box" && q.col == 0xEAB308 && q.l >= c2.keysL && q.t < 45) amber = true;
        check(c2.lvpOn && textOp(O, "Levels") && amber && c2.lvpPs + c2.lvpCr == 0 && c2.lvpWhy.find("grid not fresh") == 0, "a stale grid: the profile, amber dot, no PS / CR (" + c2.lvpWhy + ")");
        // ---- 2b. no MenthorQ grid at all (no OV rows): the 2.97.0 badge column
        dealerFile(true); CUR = &a; X.loadHostState(); X.loadedPath.clear(); X.saveHostState();
        drawOn(X, a, MOCK_CHART); O = drawOn(X, a, MOCK_CHART);
        const DealerProfile::ColsState c3 = colsOf(X, a);
        check(!c3.lvpOn && !textOp(O, "Levels") && statusLine("LEVELS_PROFILE").find("off - the 2.97.0 badges") != std::string::npos, "no grid: the old badge column (" + c3.lvpWhy + ")");
        bool anyBadge = false; for (const Op& q : O) if (q.kind == "text" && q.l >= c3.keysL && (q.text.rfind("PF", 0) == 0 || q.text.rfind("PD", 0) == 0)) anyBadge = true;
        check(anyBadge, "the levels still show");
        CUR = &a; X.destroy();
    }
    // ---- 3. a narrow chart: the column squeezed under 150 px -> the old badges, no crash
    {   PW = 640; dealerWithGrid("2026-10-13", 53700); DealerProfile X; prime(X, a, "ES", &lv); postW("LRA_LCW_", a, 112);
        drawOn(X, a, MOCK_CHART); std::vector<Op> O = drawOn(X, a, MOCK_CHART); const DealerProfile::ColsState c = colsOf(X, a);
        std::printf("  narrow: keys w %d lvp %d (%s)\n", c.keysW, (int)c.lvpOn, c.lvpWhy.c_str());
        check(c.keysW >= lvp::MIN_W ? c.lvpOn : !c.lvpOn, "under 220 px the old badges, else the profile");
        CUR = &a; X.destroy();
    }
    // ---- 4. two charts in one DLL: chart B (stale grid file is the same file -> both fresh) drawn after A; per-chart state kept
    {   PW = 2400; dealerWithGrid("2026-10-13", 53700); DealerProfile X; prime(X, a, "ES", &lv);
        Chart b = loadBars("14:30"); b.user = nullptr; prime(X, b, "ES", &lv);
        drawOn(X, a, "ES 3m #A"); drawOn(X, b, "ES 3m #B"); std::vector<Op> OA = drawOn(X, a, "ES 3m #A");
        const DealerProfile::ColsState cA = colsOf(X, a);
        check(cA.lvpOn && textOp(OA, "Levels"), "chart A keeps its Levels Profile after chart B drew");
        CUR = &b; X.destroy(); CUR = &a; X.destroy();
    }
    // ---- 5. (2.99.2, review) the chart on the next month while the file still names the old one: a small gap is timing (as the Options Profile), a roll spread shifts the strikes
    for (int roll = 0; roll < 2; ++roll) {
        PW = 2400; dealerWithGrid("2026-10-13", 53700); Chart r = loadBars("14:57", "ESH7", "ESH7", roll ? 60.0f : 2.5f); DealerProfile X; prime(X, r, "ES", &lv);
        drawOn(X, r, "ES 3m #R"); drawOn(X, r, "ES 3m #R"); CUR = &r; X.loadHostState(); std::printf("  roll %d: offset %.2f\n", roll, (double)X.off);
        check(roll ? X.off > 40.0f && X.off < 80.0f : X.off == 0.0f, roll ? "a roll spread shifts the strikes" : "a 2.5 point gap does not"); X.destroy(); }
    // ---- 6. (3.0.0, Rassul 2026-12-26 15:23 CT "it would just show the liquidity to the left of the bars that are already there") the big orders resting from lsLiquidityColumn 1.18.0
    {   PW = 2400; dealerWithGrid("2026-10-13", 53700); DealerProfile X; Chart q = loadBars("14:57"); prime(X, q, "ES", &lv); const std::string k = bb::key("LRA_LQR_", q.sym, 180, MOCK_CHART); bb::bbSet(k, std::string()); bb::bbSet(bb::key("LRA_LCW_", q.sym, 180, MOCK_CHART), std::string());
        drawOn(X, q, MOCK_CHART); std::vector<Op> O0 = drawOn(X, q, MOCK_CHART); const DealerProfile::ColsState c0 = colsOf(X, q);
        bb::bbSet(k, std::to_string(dpNowMs()) + "|1792000000|25|4|7880.5=400@1791993400,7879.25=200@1791999000,7835.25=50@1791990000,7840=50@1791990000,7850=40@1791990000,7875=30@1791990000,7872.5=900@1791999700"); drawOn(X, q, MOCK_CHART); std::vector<Op> O = drawOn(X, q, MOCK_CHART); const DealerProfile::ColsState c = colsOf(X, q);
        check(c0.keysW == 194 && c.keysW == 194 + lvp::LIQ_W && c.lvpOn, "(3.1.0) the column as wide with the record (" + std::to_string(c0.keysW) + " -> " + std::to_string(c.keysW) + ")");
        const Op* bar = nullptr; int bars = 0; for (const Op& p : O) if (p.kind == "box" && p.col == (int)lvp::C_LIQ && p.l >= c.keysL) { ++bars; if (std::abs((p.t + p.b) / 2 - yOfP(7880.0f) - 8) <= 10) bar = &p; } const Op* rt = textOp(O, "12x-600");
        const Op* ow = textOp(O, "18x-900"); check(ow && std::abs((ow->t + ow->b) / 2 - yOfP(7872.5f)) <= 14, "900 lots 2.5 points from every strike: a bar of their own at 7872.50"); check(bars == 2 && bar && rt && rt->l >= bar->l && rt->r <= bar->r + 1, "one purple bar on 7880: 12x-600 inside it");
        bool under = bar != nullptr; for (const Op& p : O) if (bar && p.kind == "box" && (p.col == 0xEF4444 || p.col == 0x7F1D1D || p.col == 0x22C55E || p.col == 0x166534) && p.l < bar->r && bar->l < p.r && p.t < bar->b && bar->t < p.b) under = false; check(under, "(3.1.0) over none of the option bars");
        check(statusLine("LEVELS_LIQUIDITY").find("live") != std::string::npos, statusLine("LEVELS_LIQUIDITY")); 
        bb::bbSet(k, std::to_string(dpNowMs()) + "|1792000000|25|4|7862.4=900@1791999700,7835.25=50@1791990000,7840=50@1791990000"); drawOn(X, q, MOCK_CHART); O = drawOn(X, q, MOCK_CHART); check(textOp(O, "18x-900"), "orders 2.4 points from a strike but at a key level: on that level's row");
        PW = 700; postW("LRA_OPW_", q, 0); drawOn(X, q, MOCK_CHART); drawOn(X, q, MOCK_CHART); { const DealerProfile::ColsState n = colsOf(X, q); std::printf("  narrow pane: column %d\n", n.keysW); check(n.keysW <= 194 || n.keysW >= lvp::MIN_W + lvp::LIQ_W, "a narrow chart: the column or less"); } PW = 2400; drawOn(X, q, MOCK_CHART);
        dealerFile(true); CUR = &q; X.loadHostState(); X.loadedPath.clear(); X.saveHostState(); for (int z = 0; z < 3; ++z) drawOn(X, q, MOCK_CHART); check(colsOf(X, q).keysW == 194, "no MenthorQ grid: no room asked (" + std::to_string(colsOf(X, q).keysW) + ")"); dealerWithGrid("2026-10-13", 53700); CUR = &q; X.loadHostState(); X.loadedPath.clear(); X.saveHostState(); for (int z = 0; z < 3; ++z) drawOn(X, q, MOCK_CHART); check(colsOf(X, q).keysW == 194 + lvp::LIQ_W, "the grid back: the room too");
        {   // (3.0.2 review) zoomed in between two strikes: the older badges and no room asked; one big order alone shows
            const float pt = PTOP, pb2 = PBOT; bb::bbSet(k, std::to_string(dpNowMs()) + "|1792000000|25|4|7880=900@1791999700"); drawOn(X, q, MOCK_CHART); O = drawOn(X, q, MOCK_CHART); check(textOp(O, "36x-900"), "900 lots at the only strike with orders: 36x-900 (the normal level = one big order)");
            const float k0 = 5.0f * std::floor(q.c.back() / 5.0f); std::printf("  last price %.2f\n", q.c.back()); PTOP = k0 + 4.6f; PBOT = k0 + 0.4f; for (int z = 0; z < 3; ++z) drawOn(X, q, MOCK_CHART); check(colsOf(X, q).keysW == 194 && !colsOf(X, q).lvpOn, "no strike on screen: no room asked (" + std::to_string(colsOf(X, q).keysW) + ", " + colsOf(X, q).lvpWhy + ")"); check(statusLine("LEVELS_LIQUIDITY").find("no bars: no strike on screen") != std::string::npos, "the status says why: " + statusLine("LEVELS_LIQUIDITY"));
            PTOP = 7861.0f; PBOT = 7838.0f; bb::bbSet(k, std::to_string(dpNowMs()) + "|1792000000|25|4|7850=900@1791999700"); for (int z = 0; z < 3; ++z) O = drawOn(X, q, MOCK_CHART); { const DealerProfile::ColsState n = colsOf(X, q); int nm = 0; for (const Op& p : O) if (p.kind == "text" && (p.text.rfind("PD", 0) == 0 || p.text.rfind("PF", 0) == 0 || p.text.rfind("PW", 0) == 0) && p.l >= n.keysL) ++nm; std::printf("  no level on screen: rows %d, level names in the column %d\n", n.lvpRows, nm); check(n.lvpOn && n.lvpRows >= 3 && textOp(O, "Levels") && textOp(O, "36x-900"), "no key level on screen: the strikes and the liquidity are drawn (was an empty column)"); }
            dealerFile(true); CUR = &q; X.loadHostState(); X.loadedPath.clear(); X.saveHostState(); for (int z = 0; z < 3; ++z) drawOn(X, q, MOCK_CHART); check(colsOf(X, q).keysW == 194 && !colsOf(X, q).lvpOn && statusLine("LEVELS_LIQUIDITY").find("no bars: no MenthorQ grid") != std::string::npos, "no level on screen and no grid: no room, the status says so: " + statusLine("LEVELS_LIQUIDITY")); dealerWithGrid("2026-10-13", 53700); CUR = &q; X.loadHostState(); X.loadedPath.clear(); X.saveHostState();
            PTOP = pt; PBOT = pb2; for (int z = 0; z < 3; ++z) drawOn(X, q, MOCK_CHART); check(colsOf(X, q).keysW == 194 + lvp::LIQ_W && colsOf(X, q).lvpOn, "back: the profile and the room"); }
        bb::bbSet(k, std::string("junk")); drawOn(X, q, MOCK_CHART); O = drawOn(X, q, MOCK_CHART); int left2 = 0; for (const Op& p : O) if (p.kind == "box" && p.col == (int)lvp::C_LIQ) ++left2; check(left2 == 0 && colsOf(X, q).lvpOn, "an unreadable record: no bar, the column stays");
        bb::bbSet(k, std::string()); drawOn(X, q, MOCK_CHART); O = drawOn(X, q, MOCK_CHART); check(O.size() == O0.size() && colsOf(X, q).keysW == 194, "the Liquidity column gone: the column as before"); CUR = &q; X.destroy(); }
    // ---- 7. (3.1.0) the chart's right margin follows the narrower column: his gold chart (reads 380, no pixels per bar), asked once, a hand-set one stays, a refusing chart is left alone
    {   PW = 2400; dealerWithGrid("2026-10-13", 53700); DealerProfile X; Chart q = loadBars("14:57"); prime(X, q, "ES", &lv); MOCK_CHART = "ES 3m #M"; MockOpts& mo = mockOpt(); mo.margin = 380; mo.ppb = 0; mo.sets = 0; mo.fail = false; CUR = &q;
        g_lcW = 112; X.preCalc(); check(mo.margin == 194 + cb::GAP_PX + 36 && mo.sets == 1, "opened: 380 -> " + std::to_string(mo.margin) + " px before the first draw");
        for (int z = 0; z < 4; ++z) { drawOn(X, q, MOCK_CHART); CUR = &q; X.calc(0); X.preCalc(); } check(mo.margin == 250 && mo.sets == 1, "after draws: the same, not asked again (" + std::to_string(mo.margin) + ", " + std::to_string(mo.sets) + ")");
        mo.margin = 300; for (int z = 0; z < 4; ++z) { drawOn(X, q, MOCK_CHART); CUR = &q; X.calc(0); X.preCalc(); } check(mo.margin == 300 && mo.sets == 1, "a margin set by hand stays"); CUR = &q; X.destroy();
        DealerProfile Y; prime(Y, q, "ES", &lv); MOCK_CHART = "ES 3m #N"; MockOpts& m2 = mockOpt(); m2.margin = 380; m2.ppb = 0; m2.sets = 0; m2.fail = true; for (int z = 0; z < 9; ++z) { drawOn(Y, q, MOCK_CHART); CUR = &q; Y.calc(0); Y.preCalc(); } check(m2.margin == 380 && m2.sets == 0, "a chart that refuses is left alone"); m2.fail = false; CUR = &q; Y.loadHostState(); check(Y.cs.setFail == 1, "and asked again only after 10 s (" + std::to_string(Y.cs.setFail) + ")"); Y.cs.marginFailMs -= 10001; Y.saveHostState(); Y.calc(0); check(m2.margin == 250, "it accepts later: 250"); CUR = &q; Y.destroy(); MOCK_CHART = "ES 3m #S"; }
    // ---- 8. (3.2.0, Rassul 2026-12-27 15:16 CT "fix") the exchange's orders from the bridge (LRA-BookRows): the session chart's lots, the last session's VPoc and LPoc
    {   PW = 2400; dealerWithGrid("2026-10-13", 53700); DealerProfile X; Chart q = loadBars("14:57"); prime(X, q, "ES", &lv); const std::string k = bb::key("LRA_LQR_", q.sym, 180, MOCK_CHART);
        const auto rowsT = [](const std::string& s) { std::string r = s; const size_t a = r.find("chain "); return a == std::string::npos ? r : r.substr(a); };
        const std::string irt = "|1792000000|25|4|7880.5=400@1791993400,7879.25=200@1791999000,7835.25=50@1791990000,7840=50@1791990000,7850=40@1791990000,7875=30@1791990000";
        bb::bbSet(k, std::to_string(dpNowMs()) + irt); std::remove(fl("LRA-BookRows-ES.csv").c_str()); drawOn(X, q, MOCK_CHART); std::vector<Op> A = drawOn(X, q, MOCK_CHART); const std::string kA = rowsT(statusLine("KEY_OPT")), sA = statusLine("LEVELS_LIQUIDITY");
        check(textOp(A, "12x-600") && sA.find("IRT (exchange no file") != std::string::npos && !textOp(A, "VPoc"), "no file from the bridge: IRT's own orders, as before (" + sA + ")");
        const long long now = X.ctNowSec(), day = lln::dayStart(now); const auto book = [&](const std::string& mkt, long long to, const char* st, const std::string& rows, int n) { put("LRA-BookRows-ES.csv", "BRN1|" + mkt + "|ESZ6|" + std::to_string(day) + "|" + std::to_string(to) + "|" + st + "|40\n" + rows + "END|" + std::to_string(n) + "\n"); };
        const auto draw = [&]() { CUR = &q; X.loadHostState(); X.cs.book.ms = -1; X.saveHostState(); drawOn(X, q, MOCK_CHART); return drawOn(X, q, MOCK_CHART); };
        const std::string R = "O|0|7880|344|1791990000|1\nO|0|7880.25|60|1791990000|0\nO|1|7835|50|1791990000|0\nO|1|7840|44|1791990000|1\nO|1|7850|50|1791990000|0\nO|0|7875|50|1791990000|0\nS|VPoc|7858.25|0\nS|LPoc|7852.5|44\n";
        book("ES", now - 5, "live", R, 8); std::vector<Op> O = draw(); const DealerProfile::ColsState c = colsOf(X, q); const std::string sl = statusLine("LEVELS_LIQUIDITY"); std::printf("  %s\n", sl.c_str());
        check(c.bookOn && sl.find("exchange (BookRows") != std::string::npos, "the exchange's orders are used");
        check(textOp(O, "7x-344") && !textOp(O, "12x-600"), "7,880: 344 lots at one price, as the session chart says, not 404"); check(textOp(O, "44"), "a session line under 2x: its lots alone");
        const Op* vp = nullptr; const Op* lp = nullptr; for (const Op& p : O) if (p.kind == "text" && p.l >= c.keysL) { if (p.text == "VPoc" || p.text == "VPoc+") vp = &p; if (p.text == "LPoc" || p.text == "LPoc+") lp = &p; }
        bool cy = false, pu = false; for (const Op& p : O) if (p.kind == "box" && p.l >= c.keysL) { if (vp && p.col == lln::C_VPOC && p.l <= vp->l && p.r >= vp->r && p.t <= vp->t + 8 && p.b >= vp->b - 4) cy = true; if (lp && p.col == lln::C_LINE && p.l <= lp->l && p.r >= lp->r && p.t <= lp->t + 8 && p.b >= lp->b - 4) pu = true; }
        if (vp && lp && !(cy && pu)) { std::printf("  VPoc text %d,%d-%d,%d '%s' LPoc %d,%d-%d,%d '%s'\n", vp->l, vp->t, vp->r, vp->b, vp->text.c_str(), lp->l, lp->t, lp->r, lp->b, lp->text.c_str()); for (const Op& p : O) if (p.kind == "box" && p.l >= c.keysL && p.r <= c.keysL + 70 && p.t > vp->t - 20 && p.b < lp->b + 60) std::printf("  box %d,%d-%d,%d %06lx %06lx\n", p.l, p.t, p.r, p.b, p.col, p.col2); }
        check(vp && lp && cy && pu, "VPoc in cyan, LPoc in purple"); check(vp && std::abs((vp->t + vp->b) / 2 - yOfP(7860.0f)) <= 18 && lp && std::abs((lp->t + lp->b) / 2 - yOfP(7852.5f)) <= 24, "on their strikes");
        int ln = 0; for (const Op& p : O) if (p.kind == "line" && p.t == p.b && (p.t == yOfP(7858.25f) || p.t == yOfP(7852.5f)) && p.r - p.l > 200 && p.l < c.keysL) ++ln; check(ln == 0, "no line of theirs across the chart");
        check(rowsT(statusLine("KEY_OPT")) == kA, "PS and CR are the same with and without them: " + kA + " / " + rowsT(statusLine("KEY_OPT")));
        { std::string pf; bb::bbGet(bb::key("LRA_PFL_", q.sym, 180, MOCK_CHART), pf); check(pf.find("Poc") == std::string::npos && pf.find("PFH") != std::string::npos, "the other columns do not get them"); }
        { std::vector<Op> O2 = drawOn(X, q, MOCK_CHART); check(O2.size() == O.size(), "a second draw draws the same"); }
        std::vector<Op> chips; for (const Op& p : O) if (p.kind == "box" && p.l >= c.keysL + 3 && p.r <= c.keysL + 62 && p.b - p.t <= 20 && p.t > 60) chips.push_back(p); int ov = 0; for (size_t i = 0; i < chips.size(); ++i) for (size_t j = i + 1; j < chips.size(); ++j) if (chips[i].l < chips[j].r && chips[j].l < chips[i].r && chips[i].t < chips[j].b && chips[j].t < chips[i].b) ++ov; check(chips.size() >= 5 && ov == 0, "badges: none over another (" + std::to_string(chips.size()) + ")");
        book("ES", now - 1000, "live", R, 8); O = draw(); check(textOp(O, "12x-600") && !colsOf(X, q).bookOn && statusLine("LEVELS_LIQUIDITY").find("stopped 16 min ago") != std::string::npos, "the bridge stopped: IRT's own orders again (" + statusLine("LEVELS_LIQUIDITY") + ")");
        book("CL", now - 5, "live", R, 8); O = draw(); check(textOp(O, "12x-600"), "another market's file: not used"); book("ES", now - 5, "live", R, 7); for (int z = 0; z < 6; ++z) O = draw(); check(textOp(O, "12x-600"), "a cut file: not used");
        bb::bbSet(k, std::string()); book("ES", now - 5, "live", R, 8); O = draw(); check(textOp(O, "7x-344"), "without the Liquidity column on the chart too"); book("ES", now - 5, "live", "", 0); O = draw(); check(!textOp(O, "7x-344") && colsOf(X, q).lvpOn, "no orders: no bars");
        std::remove(fl("LRA-BookRows-ES.csv").c_str()); CUR = &q; X.destroy(); }
    // ---- 9. (3.2.0) the levels computed from the chart's candles: Asia and London by the session chart's times on the chart, by the old ones in the shared file
    {   PW = 2400; dealerWithGrid("2026-10-13", 53700); DealerProfile X; Chart q; q.root = "ES"; q.sym = "ESZ6"; unsigned r = 7; float p = 7850; const long d13 = 20739;   // 2026-10-13, a Tuesday
        for (long s = (d13 - 2) * 86400L + 61380; s <= d13 * 86400L + 53820; s += 180) { const long tod = s % 86400; if (tod > 57600 && tod <= 61200) continue; r = r * 1103515245u + 12345u; const float o = p; p = std::min(7890.0f, std::max(7815.0f, p + 0.25f * (float)((int)((r >> 16) % 33) - 16))); q.dt.push_back((unsigned long)s); q.o.push_back(o); q.h.push_back(std::max(o, p) + 0.75f); q.l.push_back(std::min(o, p) - 0.5f); q.c.push_back(p); q.v.push_back(500); }
        prime(X, q, "ES"); CUR = &q; X.loadHostState(); X.klc["ES"] = DealerProfile::KLC(); X.saveHostState(); std::remove(fl("LRA-KeyLevels-ES.csv").c_str()); drawOn(X, q, MOCK_CHART); drawOn(X, q, MOCK_CHART); CUR = &q; X.loadHostState(); const std::vector<klv::Merged> K = X.klc["ES"].v; X.saveHostState();
        double ah = -1e9, al = 1e9, lh = -1e9, ll = 1e9, oh = -1e9, ol = 1e9, h7 = -1e9, l7 = 1e9; const long last = (long)(q.dt.back() / 86400);
        for (size_t i = 0; i < q.dt.size(); ++i) { const long long s = (long long)q.dt[i] - last * 86400LL; if (s > -7 * 3600 && s <= 2 * 3600) { ah = std::max(ah, (double)q.h[i]); al = std::min(al, (double)q.l[i]); } if (s > -6 * 3600 && s <= 2 * 3600) { oh = std::max(oh, (double)q.h[i]); ol = std::min(ol, (double)q.l[i]); }
            if (s > 2 * 3600 && s <= 8 * 3600 + 1800) { lh = std::max(lh, (double)q.h[i]); ll = std::min(ll, (double)q.l[i]); } if (s > 2 * 3600 && s <= 7 * 3600 + 1800) { h7 = std::max(h7, (double)q.h[i]); l7 = std::min(l7, (double)q.l[i]); } }
        const auto at = [](const std::vector<klv::Merged>& V, const char* n) { for (const klv::Merged& m : V) if (("/" + m.name + "/").find("/" + std::string(n) + "/") != std::string::npos) return m.price; return 0.0; };
        std::vector<klv::Merged> F; { std::stringstream f(slurp(fl("LRA-KeyLevels-ES.csv"))); std::string l; while (std::getline(f, l)) if (l.rfind("L|", 0) == 0) { const size_t a = l.find('|', 2), b = l.find('|', a + 1); F.push_back(klv::Merged{ l.substr(2, a - 2), std::atof(l.substr(a + 1, b - a - 1).c_str()), false }); } }
        std::printf("  chart Asia %.2f %.2f London %.2f %.2f | file Asia %.2f %.2f London %.2f %.2f | bars %.2f %.2f %.2f %.2f / %.2f %.2f %.2f %.2f\n", at(K, "AsiaHI"), at(K, "AsiaLO"), at(K, "LonHI"), at(K, "LonLO"), at(F, "AsiaHI"), at(F, "AsiaLO"), at(F, "LonHI"), at(F, "LonLO"), ah, al, lh, ll, oh, ol, h7, l7);
        check(at(K, "AsiaHI") == ah && at(K, "AsiaLO") == al && at(K, "LonHI") == lh && at(K, "LonLO") == ll, "on the chart: 5 PM to 2 AM, 2 AM to the open"); check(at(F, "AsiaHI") == oh && at(F, "AsiaLO") == ol && at(F, "LonHI") == h7 && at(F, "LonLO") == l7, "in the shared file: as before");
        for (const char* n : { "PDH", "PDL", "PFH", "PFL", "ONH", "ONL", "Open" }) check(at(K, n) == at(F, n), std::string("the others are the same: ") + n); CUR = &q; X.destroy(); }
    std::printf("RESULT %d passed, %d failed\n", PASSES, FAILS);
    return FAILS ? 1 : 0;
}
