// t_klvhost2210.cpp - Price Wave 2.21.0: the 3-minute chart posts and keeps its session levels, the 240-minute chart of the same contract takes them (file at the start, then the post),
// walks its candles again only when they changed, and drops them on another contract.
// 1) g++ -std=c++17 -w -DLSPERF_FAKE -DHB_FAKE -DPOSTER -I../tests_liqprofile/mock -I.. t_klvhost2210.cpp -o p && ./p <NQ.txt>     2) the same without -DPOSTER -o r && ./r <NQ.txt>   (in this order: r reads p's file)
#define SWC_ZIG 1
#ifndef POSTER
#define SWC_HTF 1
#endif
#define SWC_TEST_CLOCK 1
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../SweepCob.cpp"
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sys/stat.h>
#include <unistd.h>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
static void burn(double s) { const std::clock_t a = std::clock(); volatile double x = 0; while ((double)(std::clock() - a) / CLOCKS_PER_SEC < s) x += 1; }
static void put(mock::Host& h, long long t, double o, double hi, double l, double c, double v) { mock::Bar b; b.time = (unsigned long)t; b.open = (float)o; b.high = (float)hi; b.low = (float)l; b.close = (float)c; b.volume = (unsigned long)v; h.bars.push_back(b); }
int main(int ac, char** av) {
    if (ac < 2) return 2; setenv("TZ", "UTC", 1); tzset(); const std::string root = "klvhost_tmp", flex = root + "/InvestorRT/rtx/lsFlexLevels";
    for (const char* d : { "", "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels", "/InvestorRT/rtx/lsFlexLevels/SweepCob" }) mkdir((root + d).c_str(), 0755); setenv("USERPROFILE", root.c_str(), 1);
    std::vector<swc::Bar> B; { std::ifstream in(av[1]); swc::Bar b; while (in >> b.t >> b.o >> b.h >> b.l >> b.c >> b.v) B.push_back(b); } chk(B.size() > 20000, "bars"); const std::string key = bb::key("LRA_KLV_", "NQH7", 0, std::string()), path = flex + "/SweepCob/keylv-NQH7.txt";
    auto rd = [&]() { std::ifstream f(path.c_str(), std::ios::binary); return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); };
#ifdef POSTER
    mock::Host es; es.symbol = "NQH7"; es.root = "NQ"; es.chart = "nq3"; es.seconds = 180; es.tick = 0.25f; es.priceBase = 26800.0f; mock::current = &es; const size_t a = B.size() - 5000 - 1200, z = B.size() - 1200; for (size_t i = a; i < z; ++i) put(es, B[i].t, B[i].o, B[i].h, B[i].l, B[i].c, B[i].v);
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false); std::string v; chk(S && bb::bbGet(key, v) && v.size() > 200, "the 3-minute chart posts: " + std::to_string(v.size())); klp::Map M, F; chk(klp::decode(v, M) && M == klp::pick(S->E.L), "exactly its own levels, sessions " + std::to_string(M.size()));
    chk(klp::fileParse(rd(), "NQH7", F) && F == M, "and keeps them in the file"); const size_t n0 = M.size(); int posts = 0, writes = 0; std::string lv = v, lf = rd();
    for (size_t i = z; i < B.size(); ++i) { put(es, B[i].t, B[i].o, B[i].h, B[i].l, B[i].c, B[i].v); x->calc(0); std::string q; bb::bbGet(key, q); if (q != lv) { ++posts; lv = q; } }
    klp::decode(lv, M); chk(posts >= 2 && posts <= 4 && M.size() == n0 + (size_t)posts, "one new post a session: " + std::to_string(posts) + " in 1,200 candles, sessions " + std::to_string(M.size()));
    S->klvTry = -100000; x->calc(0); chk(klp::fileParse(rd(), "NQH7", F) && F == M, "the file follows"); lf = rd(); for (int i = 0; i < 50; ++i) { S->klvTry = -100000; x->calc(0); if (rd() != lf) ++writes; } chk(writes == 0 && !S->klvDirty, "nothing new = nothing written");
    x->destroy(); delete x; std::string q; chk(bb::bbGet(key, q) && q == lv, "the post stays when the chart closes");
    {   // a restart with less history: the older days stay
        mock::Host e2 = es; e2.chart = "nq3b"; e2.bars.erase(e2.bars.begin(), e2.bars.end() - 2000); mock::current = &e2; bb::bbSet(key, std::string()); SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); klp::Map N; chk(bb::bbGet(key, q) && klp::decode(q, N) && N == M, "after a restart with 2,000 candles the older days are still posted (" + std::to_string(N.size()) + ")"); y->destroy(); delete y; }
    {   // (review 1) a history that starts at 5:06 PM on a session whose high or low was made in its first candles: that overnight high / low is not posted, the kept one stays
        size_t at = 0; for (size_t i = B.size() - 1; i > 20000 && !at; --i) { const long long k = aln::sess(B[i].t); if (B[i].t != k * 86400 - 7 * 3600 + 180) continue; double h = -1e9, l = 1e9, h2 = -1e9, l2 = 1e9; for (size_t j = i; j < B.size() && B[j].t <= k * 86400 + 510 * 60; ++j) { h = std::max(h, B[j].h); l = std::min(l, B[j].l); if (j >= i + 2) { h2 = std::max(h2, B[j].h); l2 = std::min(l2, B[j].l); } } if (h != h2 || l != l2) at = i; }
        chk(at > 0, "a session with its overnight high or low in the first two candles"); const long ses = (long)aln::sess(B[at].t); std::remove(path.c_str()); bb::bbSet(key, std::string());
        auto run = [&](size_t from, const char* ch) { mock::Host e; e.symbol = "NQH7"; e.root = "NQ"; e.chart = ch; e.seconds = 180; e.tick = 0.25f; mock::current = &e; for (size_t i = from; i < std::min(B.size(), from + 1500); ++i) put(e, B[i].t, B[i].o, B[i].h, B[i].l, B[i].c, B[i].v); SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); y->destroy(); delete y; klp::Map N; std::string w; bb::bbGet(key, w); klp::decode(w, N); return N; };
        const klp::Map R = run(at - 600, "a"); klp::Map W = run(at + 2, "b"); chk(R.count(ses) && R.at(ses).count("ONH") && W[ses]["ONH"] == R.at(ses).at("ONH") && W[ses]["ONL"] == R.at(ses).at("ONL"), "the right ones stay"); std::remove(path.c_str()); bb::bbSet(key, std::string()); W = run(at + 2, "c"); chk(W.count(ses) && !W[ses].count("ONH") && !W[ses].count("ONL") && W[ses].count("LonHI"), "none posted when nothing is kept"); }
    {   // (review 2) a file that cannot be opened is not written over; a garbled one is put aside
        const std::string keep = klp::fileText("NQH7", klp::Map{ { 20000, klp::Lv{ { "ONH", 1.0 } } } }); std::remove(path.c_str()); mkdir(path.c_str(), 0755);   // a folder of that name = there, not readable as a file
        mock::Host e; e.symbol = "NQH7"; e.root = "NQ"; e.chart = "lk"; e.seconds = 180; e.tick = 0.25f; mock::current = &e; for (size_t i = B.size() - 1500; i < B.size(); ++i) put(e, B[i].t, B[i].o, B[i].h, B[i].l, B[i].c, B[i].v); bb::bbSet(key, std::string());
        SWC_CLASS* y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); SWState* T = y->slot_.get(y, false); struct stat st; const bool locked = !T->klvFile; chk(bb::bbGet(key, q) && !q.empty(), "its own levels are posted at once"); if (locked) { chk(::stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode) && T->klvDirty, "nothing written over it"); }
        ::rmdir(path.c_str()); { std::ofstream f(path.c_str(), std::ios::binary); f << keep; } T->klvLd = -1; T->klvFile = false; T->klvTry = -100000; y->calc(0); klp::Map N; chk(T->klvFile && klp::fileParse(rd(), "NQH7", N) && N.count(20000) && N.size() > 2 && bb::bbGet(key, q) && q.find("20000:") != std::string::npos, "opened later: the old day kept, the new ones added"); y->destroy(); delete y;
        { std::ofstream f(path.c_str(), std::ios::binary | std::ios::trunc); f << "garbage"; } y = static_cast<SWC_CLASS*>(CreateExtension()); y->calc(0); chk(klp::fileParse(rd(), "NQH7", N) && ::stat((path + ".bad").c_str(), &st) == 0, "a garbled file: put aside as .bad, a new one written"); y->destroy(); delete y;
        std::remove((path + ".bad").c_str()); std::remove(path.c_str()); { std::ofstream f(path.c_str(), std::ios::binary); f << lf; } }   // the file for the second program
#else
    klp::Map F; chk(klp::fileParse(rd(), "NQH7", F) && F.size() > 8, "run the poster first: " + std::to_string(F.size())); bb::bbSet(key, std::string());
    mock::Host es; es.symbol = "NQH7"; es.root = "NQ"; es.chart = "nq4h"; es.seconds = 14400; es.tick = 0.25f; es.barW = 7; es.priceBase = 26800.0f; es.ppp = 0.3f; mock::current = &es;
    { long long k0 = -1; swc::Bar x; for (size_t i = B.size() - 20000; i < B.size(); ++i) { const swc::Bar& b = B[i]; const long long st = aln::sess(b.t) * 86400 - 7 * 3600, k = st + ((b.t - 1 - st) / 14400 + 1) * 14400; if (k != k0) { if (k0 >= 0) put(es, x.t, x.o, x.h, x.l, x.c, x.v); k0 = k; x = b; x.t = k; } else { x.h = std::max(x.h, b.h); x.l = std::min(x.l, b.l); x.c = b.c; x.v += b.v; } } put(es, x.t, x.o, x.h, x.l, x.c, x.v); }
    es.visFrom = (int)es.bars.size() - 160; es.xFrom = es.visFrom; es.visTo = (int)es.bars.size() - 1; { float lo = 1e9f, hi = 0; for (int i = es.visFrom; i <= es.visTo; ++i) { lo = std::min(lo, es.bars[(size_t)i].low); hi = std::max(hi, es.bars[(size_t)i].high); } es.priceBase = hi; es.ppp = 700.0f / (hi - lo); }
    SWC_CLASS* x = static_cast<SWC_CLASS*>(CreateExtension()); x->calc(0); SWState* S = x->slot_.get(x, false);
    auto same = [&](const klp::Map& M, const char* what) { int n = 0, bad = 0, own = 0; for (const auto& s : S->E.L) { const auto it = M.find(s.first); for (const auto& kv : s.second) if (swc::Engine::sesLv(kv.first)) { ++n; if (it == M.end()) ++own; else { const auto k = it->second.find(kv.first); if (k == it->second.end() || k->second != kv.second) ++bad; } } } chk(n > 60 && bad == 0 && own == 0, std::string(what) + ": " + std::to_string(n) + " levels, " + std::to_string(bad) + " different, " + std::to_string(own) + " of its own"); };
    same(F, "the first update, from the file"); const long long g0 = S->gen; for (int i = 0; i < 5; ++i) { burn(1.05); x->calc(0); } chk(S->gen == g0, "no new levels = the candles are not walked again"); x->draw(); int kl = 0; for (const auto& d : es.draws) if (d.type == "line") ++kl; chk(kl > 0, "it draws");
    klp::Map G = F; G[F.rbegin()->first]["PDH"] += 1.0; bb::bbSet(key, klp::encode(G)); burn(1.05); x->calc(0); chk(S->gen == g0 + (long long)(S->E.L.count(F.rbegin()->first) ? 1 : 0), "a new post: walked once when the day is on the chart"); { klp::Map G2 = G; G2[F.begin()->first + 3]["PDH"] += 1.0; G = G2; const long long g1 = S->gen; bb::bbSet(key, klp::encode(G)); burn(1.05); x->calc(0); chk(S->gen == g1 + 1, "an older day changed: walked once"); }; same(G, "the post's levels"); burn(1.05); x->calc(0); const long long g3 = S->gen; burn(1.05); x->calc(0); chk(S->gen == g3, "and only once"); { bool ok = S->vOk && !S->V.L.empty(); int today = 0; for (const auto& q : S->V.L) for (const auto& kv : q.second) if (swc::Engine::sesLv(kv.first)) { const auto it = G.find(q.first); ok = ok && it != G.end() && it->second.count(kv.first) && it->second.at(kv.first) == kv.second; if (!S->E.L.count(q.first)) ++today; } chk(ok, "the live view has them too"); chk(today == 8 || S->V.L.size() == S->E.L.size(), "today's, from its first candle past the open (" + std::to_string(today) + ")"); }
    bb::bbSet(key, "KLV1|garbled"); burn(1.05); x->calc(0); chk(S->gen == g3, "a garbled post changes nothing"); same(G, "still the last good ones"); bb::bbSet(key, std::string()); burn(1.05); x->calc(0); same(G, "the 3-minute chart gone: they stay");
    es.symbol = "NQM7"; burn(1.05); x->calc(0); { int n = 0; for (const auto& s : S->E.L) for (const auto& kv : s.second) if (swc::Engine::sesLv(kv.first)) ++n; chk(n == 0 && S->klv.empty() && !S->E.L.empty(), "another contract: none of the old one's, its full-session and week levels only (" + std::to_string(n) + ")"); }
    x->destroy(); delete x;
#endif
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
