// t_opf240.cpp -- lsOptionsProfile 2.4.0 on the mock SDK (Rassul 2026-12-21 18:37 CT "make the options in irt work so we dont have these
// issues with excel", 20:52 "yes"): THE FEED - the gold options imported into IRT (.All Symbols) read every second and written as
// lsFlexLevels\LRA-OptStream-GC-<series>.csv; one chart per market writes it; the 1 s timer keeps it going without ticks; the series rolls on
// at its expiry; the Options Profile's own read follows the file it wrote.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor
//     -Imock -I.. t_opf240.cpp ; run from tests_optprofile
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../OptionsProfile.cpp"
#include "OptProbe.h"   // the session / weekday helpers for the test's series names
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static int fails = 0, checks = 0;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
static std::string get(const std::string& p) { std::ifstream f(p.c_str(), std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static void cyc(cppExtension* x, mock::Host& H) { mock::current = &H; H.draws.clear(); x->calc(0); x->draw(); }
// the gold weekly series of a day (days since 1970): Mon-Thu G<n>M/T/W/R, Fri OG<n>; the month letter + the year's last digit
static std::string goldSeries(long long day) {
    int y = 0, m = 0, d = 0; opb::civil(day, y, m, d); const int wd = opb::weekday(day); if (wd < 1 || wd > 5) return std::string();
    const int n = (d - 1) / 7 + 1; static const char* M = "FGHJKMNQUVXZ"; std::string s = wd == 5 ? "OG" + std::to_string(n) : "G" + std::to_string(n) + std::string(1, "MTWR"[wd - 1]);
    return s + M[m - 1] + std::to_string(y % 10); }
int main()
{
    setenv("TZ", "America/Chicago", 1); tzset();
    const std::string root = "opf240_tmp"; mkdir(root.c_str(), 0755);
    for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1);
    const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/";
    int ny = 0; const long long nk = opfNowKey(ny);
    // the next two gold series still trading (from today's date: the test keeps working on any day)
    std::vector<std::pair<std::string, long long> > ser;
    for (long long day = nk / 86400; day < nk / 86400 + 10 && ser.size() < 2; ++day) { const std::string s = goldSeries(day); if (s.empty()) continue;
        const long long e = ofl::seriesExpiry(s, "GC", ny); if (e > nk) ser.push_back(std::make_pair(s, e)); }
    CHECK(ser.size() == 2);
    if (ser.size() < 2) return 1;
    const std::string s1 = ser[0].first, s2 = ser[1].first;
    std::printf("  series %s (expires %s) then %s\n", s1.c_str(), ofl::hm12(ser[0].second).c_str(), s2.c_str());
    // no options in IRT yet
    mock::allSymbols() = { "GCG7", "ESH7", "E3AZ6 C7400" };
    mock::quotes()["GCG7"] = { { SYM_BID, 3630.4f }, { SYM_ASK, 3630.6f }, { SYM_LAST, 3630.5f }, { SYM_VOL, 80660.f }, { SYM_PREVCLOSE, 3635.9f } };
    mock::Host gc; gc.symbol = "GCG7"; gc.root = "GC"; gc.chart = "gc3"; gc.seconds = 180; gc.tick = 0.1f; gc.priceBase = 3600; gc.ppp = 5; gc.paneBottom = 900;
    const unsigned long t0 = (unsigned long)std::time(nullptr) - 180 * 59;
    for (int i = 0; i < 60; ++i) { mock::Bar b; b.time = t0 + (unsigned long)i * 180; b.open = 3630; b.high = 3632; b.low = 3628; b.close = 3630.5f; gc.bars.push_back(b); }
    mock::current = &gc; cppExtension* x = CreateExtension(); x->setup(); x->init();
    cyc(x, gc);
    OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false);
    CHECK(S != nullptr);
    if (!S) return 1;
    // (ON HOLD, Rassul 22:18 "lets hold off on this approach") no switch file: no owner, no timer, no .All Symbols read, no file - as 2.3.0
    {   const long pr0 = mock::pageReads(); for (int i = 0; i < 3; ++i) { S->feedMs = -100000; S->feedListMs = -100000; cyc(x, gc); }
        CHECK(!S->feedOn && !S->feedOwner && !S->feedTimerOn && mock::timers().empty() && mock::pageReads() == pr0 && OptionsProfile::feedOwners().empty());
        S->statusMs = -100000; x->calc(0);
        CHECK(get(flex + "OptionsProfile.status-GC-180-GCG7.txt").find("FEED,off,off (on hold") != std::string::npos); }
    {   std::FILE* f = std::fopen((flex + "LRA-OptFeed-ON.txt").c_str(), "wb"); if (f) std::fclose(f); }   // turned on
    S->feedOnMs = -100000; cyc(x, gc);
    CHECK(S->feedOwner && S->feedTimerOn && mock::timers().count(S->feedTimerId) && mock::timers()[S->feedTimerId] == 500);   // (REVIEW-240 S2) 500 ms
    CHECK(S->feedSeries.empty() && S->feedWhy == "no option of this market imported into IRT" && S->feedWrites == 0);
    CHECK(!S->feedHasList && S->read.status == "No stream - open board");   // (REVIEW-240 S4 / S7) no import list: the old words, the list looked at every 5 min
    {   std::FILE* f = std::fopen((flex + "LRA-OptSymbols-GC-next.txt").c_str(), "wb"); if (f) { std::fputs("x\r\n", f); std::fclose(f); }
        S->feedListFileMs = -100000; S->feedListMs = -100000; S->feedMs = -100000; S->streamMs = -100000; cyc(x, gc);
        CHECK(S->feedHasList && S->read.status == "Import GC strikes"); }   // the reader's import list is there: the chart says what to do
    // he imports s1 (3600..3660 every 5, calls and puts) and s2 (3640 only); an expired Monday and another market's options are there too
    std::vector<std::string> L = { "GCG7", "G3MZ6 P3700", "E3AZ6 C7400" };
    for (int k = 3600; k <= 3660; k += 5) for (const char* cp : { "C", "P" }) { const std::string sy = s1 + " " + cp + std::to_string(k); L.push_back(sy);
        mock::quotes()[sy] = { { SYM_BID, (float)(k / 100.0) }, { SYM_ASK, (float)(k / 100.0 + 1) }, { SYM_BIDSIZE, 10 }, { SYM_ASKSIZE, 5 }, { SYM_VOL, cp[0] == 'P' ? 7.f : 0.f }, { SYM_PREVCLOSE, 20 } }; }
    L.push_back(s2 + " P3640"); mock::allSymbols() = L;
    S->feedListMs = -100000; S->feedMs = -100000; cyc(x, gc);
    const std::string fn = "LRA-OptStream-GC-" + s1 + ".csv";
    {   const ofl::Snap f1 = ofl::parse(get(flex + fn));   // (REVIEW-240 S1) the first writes: volumes blank (a 0 would read as the day's volume traded at once)
        CHECK(f1.ok && f1.rows.size() == 13 && std::isnan(f1.rows[8].p.vol) && std::isnan(f1.rows[8].c.vol) && S->feedCalls == 5 + 13 * 2 * 7); }
    for (int i = 0; i < 2; ++i) { S->feedMs = -100000; cyc(x, gc); }
    const std::string text = get(flex + fn);
    const ofl::Snap snap = ofl::parse(text);
    std::printf("  feed: %s | series %s | strikes %zu written %d | calls %lld | took %.0f ms | why %s\n", S->feedFile.c_str(), S->feedSeries.c_str(), S->feedRows.size(), S->feedRowsOut, S->feedCalls, S->feedTookMs, S->feedWhy.c_str());
    CHECK(S->feedSeries == s1 && S->feedFile == fn && S->feedRows.size() == 13 && S->feedRowsOut == 13 && S->feedWrites == 3 && S->feedWhy == "ok");
    CHECK(snap.ok && snap.series == s1 && snap.und == "GCG7" && snap.exch == "COMEX" && snap.rows.size() == 13 && snap.tag == "IRT_" + s1);
    CHECK(snap.rows[8].k == 3640 && std::fabs(snap.rows[8].p.bid - 36.4) < 1e-3 && std::fabs(snap.rows[8].p.ask - 37.4) < 1e-3 && snap.rows[8].p.vol == 7 && snap.rows[8].c.vol == 0 && std::isnan(snap.rows[8].c.last));
    CHECK(S->feedCalls == 5 + 13 * 2 * 4);   // (REVIEW-240 S3) the futures 5 + 4 per option (sizes / settle once a minute)
    CHECK(text.find(",36.4,37.4,") != std::string::npos && text.find("36.40000") == std::string::npos);   // (S8) no float noise
    // the Options Profile's own read follows the file it wrote (fresh, the chart's contract)
    S->streamMs = -100000; cyc(x, gc);
    CHECK(S->streamName == fn && S->snap.ok && S->snap.series == s1);
    // a second gold chart (60 s) does not write: one writer per market, one timer
    mock::Host g1 = gc; g1.chart = "gc1"; g1.seconds = 60; g1.data = nullptr; cyc(x, g1);
    OPState* S1 = static_cast<OptionsProfile*>(x)->slot_.get(x, false);
    CHECK(S1 && S1 != S && !S1->feedOwner && !S1->feedTimerOn && mock::timers().size() == 1);
    {   S1->statusMs = -100000; mock::current = &g1; x->calc(0);
        const std::string st = get(flex + "OptionsProfile.status-GC-60-GCG7.txt"); CHECK(st.find("FEED,not this chart (another GC chart writes it)") != std::string::npos); }
    // the timer: no write for 0.95 s -> it writes (REVIEW-240 S2: no +300 ms); written just now -> nothing
    mock::current = &gc;
    {   RTX_EVENT e; std::memset(&e, 0, sizeof e); e.type = 0; e.v.timer.id = S->feedTimerId;
        const long long w0 = S->feedWrites; S->feedMs = opfNowMs() - 950; CHECK(static_cast<OptionsProfile*>(x)->timer(&e) == RTX_OK && S->feedWrites == w0 + 1);
        CHECK(static_cast<OptionsProfile*>(x)->timer(&e) == RTX_OK && S->feedWrites == w0 + 1);
        e.v.timer.id = 12345; CHECK(static_cast<OptionsProfile*>(x)->timer(&e) == RTX_FAIL); }
    // a futures quote change moves the U time; values IRT does not have stay empty
    {   mock::quotes()["GCG7"][SYM_BID] = 3630.5f; mock::quotes()["GCG7"][SYM_ASK] = 3630.7f; S->feedMs = -100000; cyc(x, gc);
        const ofl::Snap s = ofl::parse(get(flex + fn)); CHECK(s.ok && s.fbid == 3630.5 && s.fask == 3630.7 && s.uKey > 0); }
    // (REVIEW-240 S1) no futures ask: nothing written, the reason says so
    {   const long long w0 = S->feedWrites; mock::quotes()["GCG7"][SYM_ASK] = 0.f; S->feedMs = -100000; cyc(x, gc);
        CHECK(S->feedWrites == w0 && S->feedWhy.find("waiting for the futures quote") == 0 && S->feedNoQuote > 0);
        mock::quotes()["GCG7"][SYM_ASK] = 3630.7f; S->feedMs = -100000; cyc(x, gc); CHECK(S->feedWrites == w0 + 1 && S->feedWhy == "ok"); }
    // (REVIEW-240 S5) busy: not re-entered; a pass stuck 30 s+ is let go
    {   const long long w0 = S->feedWrites; S->feedBusy = true; S->feedBusyMs = opfNowMs(); S->feedMs = -100000; cyc(x, gc); CHECK(S->feedWrites == w0);
        S->feedBusyMs = opfNowMs() - 31000; S->feedMs = -100000; cyc(x, gc); CHECK(S->feedWrites == w0 + 1 && !S->feedBusy); }
    // status
    {   S->statusMs = -100000; mock::current = &gc; x->calc(0); const std::string st = get(flex + "OptionsProfile.status-GC-180-GCG7.txt");
        CHECK(st.find("VERSION,lsOptionsProfile 3.15.0") == 0 && st.find("FEED,writing " + fn + ",ok,series " + s1) != std::string::npos && st.find("timer on") != std::string::npos);
        CHECK(st.find(", every 900 ms)") != std::string::npos && S->feedGapMs == 900);   // a fast write: once a second (slow: 10x its time, 5 s at most)
        std::printf("  %s", st.substr(st.find("FEED,"), st.find('\n', st.find("FEED,")) - st.find("FEED,") + 1).c_str()); }
    // the series expires: at once the next one (s2) is looked up and written
    {   S->feedExpiry = nk - 1; S->feedMs = -100000; cyc(x, gc);
        // s1 is still in the list and not expired by the clock: pickSeries keeps it - so the test expires it by the list (only s2 left)
        mock::allSymbols() = { "GCG7", s2 + " P3640", s2 + " C3640" }; mock::quotes()[s2 + " P3640"] = { { SYM_BID, 20 }, { SYM_ASK, 21 } };
        S->feedExpiry = nk - 1; S->feedMs = -100000; cyc(x, gc);
        CHECK(S->feedSeries == s2 && S->feedRows.size() == 1 && get(flex + "LRA-OptStream-GC-" + s2 + ".csv").find("S,3640," + s2 + "_C3640") != std::string::npos); }
    // the list is read once a minute, not every second
    {   const long pr0 = mock::pageReads(); for (int i = 0; i < 5; ++i) { S->feedMs = -100000; cyc(x, gc); } CHECK(mock::pageReads() == pr0); }
    // (REVIEW-240 S6) a series with no data (a holiday / unlisted weekly): after DEAD_MS it is skipped for the next one imported
    {   mock::allSymbols() = { "GCG7", s1 + " P3640", s1 + " C3640", s2 + " P3640" };
        mock::quotes()[s1 + " P3640"] = {}; mock::quotes()[s1 + " C3640"] = {};
        S->feedExpiry = 0; S->feedListMs = -100000; S->feedMs = -100000; cyc(x, gc);
        CHECK(S->feedSeries == s1 && S->feedEmptyMs > 0);
        S->feedEmptyMs = opfNowMs() - ofd::DEAD_MS - 1; S->feedMs = -100000; cyc(x, gc);
        CHECK(S->feedDead.count(s1) == 1 && S->feedSeries.empty());
        S->feedMs = -100000; cyc(x, gc);
        CHECK(S->feedSeries == s2 && S->feedDeadSeen == 2); }
    // (ON HOLD) the switch file removed: within 20 s the timer and the writer go
    {   std::remove((flex + "LRA-OptFeed-ON.txt").c_str()); S->feedOnMs = -100000; const long long w0 = S->feedWrites; S->feedMs = -100000; cyc(x, gc);
        CHECK(!S->feedOn && !S->feedOwner && !S->feedTimerOn && mock::timers().empty() && S->feedWrites == w0);
        std::FILE* f = std::fopen((flex + "LRA-OptFeed-ON.txt").c_str(), "wb"); if (f) std::fclose(f); S->feedOnMs = -100000; cyc(x, gc);
        CHECK(S->feedOn && S->feedOwner && S->feedTimerOn); }
    // destroy: the timer and the market's writer go; a new chart may claim it
    mock::current = &g1; x->destroy();
    mock::current = &gc; x->destroy();
    CHECK(mock::timers().empty() && OptionsProfile::feedOwners().empty());
    delete static_cast<OptionsProfile*>(x);
    std::printf("t_opf240: %d checks, %d fail\n", checks, fails);
    std::string cmd = "rm -rf " + root; if (std::system(cmd.c_str())) {}
    return fails ? 1 : 0;
}
