// t_gex.cpp - lsOptionsProfile 3.9.0: the GEX column (OptGexLogic.h). The row's reading, the numbers against MenthorQ's panel (2026-12-24 12:14 PM CT), the drawing, and the whole plugin on a chart.
// g++ -std=c++17 -DLSPERF_FAKE -fsanitize=address,undefined -Wall -Wextra -Wno-unknown-pragmas -Wno-delete-non-virtual-dtor -Imock -I.. t_gex.cpp ; run from tests_optprofile
// the clock always stands on Wednesday 2026-12-16 (or a day beside it), at the real time of day: a normal trading day whenever this is run
#if defined(__linux__)
#include <ctime>
#include <sys/syscall.h>
#include <unistd.h>
extern "C" int clock_gettime(clockid_t c, struct timespec* s) noexcept { const int r = (int)syscall(SYS_clock_gettime, c, s); if (r == 0 && c == CLOCK_REALTIME) s->tv_sec = 20803LL * 86400 + s->tv_sec % 86400; return r; }
extern "C" time_t time(time_t* t) noexcept { struct timespec s; clock_gettime(CLOCK_REALTIME, &s); if (t) *t = s.tv_sec; return s.tv_sec; }
#endif
#define main two_main
#include "t_two.cpp"
#undef main
struct PX : public cppExtension { static int y(int bar, double p) { PNT q; q.set(bar, (float)p); return (int)q.v; } };
static ogx::Feed pf(const std::string& s) { ogx::Feed F; ogx::parseLine(F, s); return F; }
int main(int argc, char** argv)
{
    // ---- the row
    { const ogx::Feed F = pf("PZNG|44040|2026-12-24|7463.00:-23500.0,7468.00:-430.2,7508.00:404.0"); CHECK(F.ok() && F.v.size() == 3 && F.v[0].first == 7463 && std::fabs(F.v[0].second + 23.5) < 1e-9 && F.t == ovl::ctKey(2026, 12, 24, 44040)); }
    for (const char* b : { "", "PZNG|", "PZG|1|2026-12-24|1:2", "PZNG|x|2026-12-24|1:2", "PZNG|44040|2026-13-24|1:2", "PZNG|86400|2026-12-24|1:2", "PZNG|44040|2026-12-24|", "PZNG|44040|2026-12-24", "PZNG|44040|2026-12-24|7463", "PZNG|44040|2026-12-24|7463:", "PZNG|44040|2026-12-24|:5",
                           "PZNG|44040|2026-12-24|7463:5,", "PZNG|44040|2026-12-24|7463:5,7463:6", "PZNG|44040|2026-12-24|7468:5,7463:6", "PZNG|44040|2026-12-24|7463:nan", "PZNG|44040|2026-12-24|7463:5x", "PZNG|44040|2026-12-24|inf:5", "PZNG|44040|2026-12-24|7463:5,7468", "PZNG|44040|2026-12-24|7463:1e12", "PZNG|44040|2026-12-24|-5:1" })
        { ogx::Feed F = pf("PZNG|44040|2026-12-24|7463:5"); CHECK(F.ok()); ogx::parseLine(F, b); CHECK(!F.ok() && F.v.empty()); }
    { std::string s = "PZNG|44040|2026-12-24|"; for (int i = 0; i < 201; ++i) s += (i ? "," : "") + std::to_string(7000 + i) + ":1"; CHECK(!pf(s).ok()); }
    // ---- the numbers as MenthorQ's panel writes them
    { const std::pair<double, const char*> q[] = { { 2.9, "2.9M" }, { -0.030, "-30K" }, { -4.9, "-4.9M" }, { 9.4, "9.4M" }, { 0.404, "404K" }, { -0.025, "-25K" }, { -0.525, "-525K" }, { -23.5, "-23.5M" }, { 0.641, "641K" }, { 2.0, "2.0M" }, { -126.3, "-126M" }, { 99.96, "100M" }, { 0.9996, "1.0M" }, { 999.7, "1.0B" }, { -1240, "-1.2B" }, { 0, "0" }, { 0.0002, "0" }, { -0.0002, "0" } };
      for (const auto& p : q) { if (ogx::numText(p.first) != p.second) std::printf("  %g -> %s\n", p.first, ogx::numText(p.first).c_str()); CHECK(ogx::numText(p.first) == p.second); } }
    // ---- when it may be shown
    // (1.2.0) the regular model's row: $ to $ millions, nothing where a strike has none, never half a map
    { ogx::Feed F; ogx::fromSnap(F, { 3.25, 3.3, 3.35, 3.4 }, { -1098551196.0, 0.0, 499.0, 12683192.0 }, 5); CHECK(F.ok() && F.t == 5 && F.v.size() == 2 && F.v[0].first == 3.25 && std::fabs(F.v[0].second + 1098.551196) < 1e-9 && ogx::numText(F.v[0].second) == "-1.1B" && ogx::numText(F.v[1].second) == "12.7M");
      ogx::fromSnap(F, { 1, 2 }, { 1000.0 }, 5); CHECK(!F.ok()); ogx::fromSnap(F, { 1, 2 }, { 1000.0, std::nan("") }, 5); CHECK(!F.ok()); ogx::fromSnap(F, { 1, 2 }, { 1000.0, 1000.0 }, 0); CHECK(!F.ok()); ogx::fromSnap(F, { 1, 2 }, { 0.0, 100.0 }, 5); CHECK(!F.ok()); ogx::fromSnap(F, {}, {}, 5); CHECK(!F.ok());
      CHECK(ogx::isIndex("ES") && ogx::isIndex("NQ") && !ogx::isIndex("GC") && !ogx::isIndex("EU") && ogx::idxMaxAge("ES") == 720 && ogx::idxMaxAge("NQ") == 1500); }
    { const long long d = ovl::ctKey(2026, 12, 24, 0); ogx::Feed F; F.v.push_back(std::make_pair(7463.0, 1.0)); F.t = d + 40000; std::string w; auto st = [&](long long t, long long now) { F.t = t; return ogx::stateOf(F, now, w); };
      CHECK(st(d + 40000, d + 40720) == 2 && w == "live" && st(d + 40000, d + 40721) == 1 && w == "old 12 min" && st(d + 40000, d + 39700) == 2 && st(d + 40000, d + 39699) == 0 && st(d + 40000, 0) == 0 && ogx::stateOf(ogx::Feed(), d + 40000, w) == 0 && w == "no net GEX in the file");
      // Thursday 12-24 closes at noon; Friday is a holiday; SPX opens again Monday 8:30
      CHECK(st(d + 44040, d + 44100) == 2 && w == "last reading (closed)" && st(d + 44040, d + 86399) == 2 && st(d + 44040, d + 86400 + 40000) == 2 && st(d + 44040, d + 3 * 86400 + 64800) == 2 && st(d + 44040, d + 4 * 86400 + 30599) == 2 && st(d + 44040, d + 4 * 86400 + 30600) == 1 && w.compare(0, 4, "old ") == 0);
      CHECK(st(d + 43200, d + 44100) == 2 && st(d + 43199, d + 44100) == 1 && w == "from before the last close" && st(d + 43140, d + 43860) == 2 && st(d + 43140, d + 43861) == 1);   // noon / a second earlier; 11:59 AM: 12 minutes of grace
      const long long e = d + 4 * 86400; CHECK(st(e + 31000, e + 31100) == 2 && st(e + 53990, e + 54000) == 2 && st(e + 53990, e + 54001) == 2 && w == "last reading (closed)" && st(e + 57540, e + 60000) == 2 && st(e + 57540, e + 86400 + 30599) == 2 && st(e + 57540, e + 86400 + 30600) == 1 && st(e + 45000, e + 60000) == 1);   // Monday
      CHECK(st(e + 54000, e + 54000 + 6 * 86400) == 1 && st(e + 53990, e + 53990 + 6 * 86400) == 1 && st(e + 53990, e + 53991 + 6 * 86400) == 0); }
    // ---- the drawing alone: any spacing, any offset, a table on it: nothing outside, nothing on top of each other, the biggest never missing
    {   std::mt19937 g(7); int n = 0; for (int rep = 0; rep < 400; ++rep) { ogx::Feed F; F.t = 1; const int N = 1 + (int)(g() % 60); for (int i = 0; i < N; ++i) F.v.push_back(std::make_pair(7400.0 + 5 * i, g() % 9 == 0 ? 0.0 : ((int)(g() % 4000) - 2000) / 10.0)); const double ppp = 0.3 + (g() % 100) / 12.0, off = (int)(g() % 40) - 20; const int top = 22, bot = 700;
            auto yOf = [&](double p) { return (int)std::lround(360 - (p - 7500 - off) * ppp); }; const bool tb = g() % 3 == 0; const int ty = 100 + (int)(g() % 400); auto keep = [&](int, int t, int, int b) { return !(tb && t < ty + 80 && b > ty); };
            auto parts = [&](int l, int t, int r, int b) { std::vector<std::vector<int> > v; if (!tb || b <= ty || t >= ty + 80) v.push_back({ l, t, r, b }); else { if (t < ty) v.push_back({ l, t, r, ty }); if (b > ty + 80) v.push_back({ l, ty + 80, r, b }); } return v; };
            const olp::Draw D = ogx::column(F, off, yOf, keep, 1, top, bot, 0, parts); CHECK(D.ok); { const olp::Draw E = ogx::column(F, off, yOf, keep, 1, top, bot, 0, parts, 10, true); CHECK(E.items.size() == D.items.size() && E.shown == D.shown); for (size_t i = 0; i < E.items.size() && i < D.items.size(); ++i) { const olp::Item &a = D.items[i], &b = E.items[i]; CHECK(a.l == b.l && a.t == b.t && a.r == b.r && a.b == b.b && a.s == b.s && b.col == (a.col == olp::C_PUT ? ogx::C_PUT_DIM : a.col == olp::C_CALL ? ogx::C_CALL_DIM : a.s == "GEX" ? olp::C_MUT : a.col)); } }   // dim = the same picture, weaker colours
            std::vector<int> yb, yt; double mx = 0, big = 0; bool any = false;
            for (const auto& q : F.v) { const int y = yOf(q.first + off); if (y >= top + ogx::HEAD_H + 9 && y <= bot - 9 && keep(1, y - 8, 91, y + 8)) { any = true; mx = std::max(mx, std::fabs(q.second)); } }
            for (const olp::Item& i : D.items) { CHECK(i.l >= 1 && i.r <= 1 + ogx::W && i.t >= top && i.b <= bot); if (tb && i.k == 0) CHECK(i.b <= ty || i.t >= ty + 80); if (i.k == 0 && i.fill != 0) { CHECK(i.l == 7 && i.r - i.l >= 2 && i.r - i.l <= ogx::BAR_MAX && i.b - i.t == olp::BAR_H); yb.push_back(i.t); if (i.r - i.l == ogx::BAR_MAX) big = mx; } if (i.k == 1 && i.s != "GEX") { CHECK(i.align == 1 && i.l == 1 + ogx::W - ogx::PAD_R && i.fs >= 10); yt.push_back(i.t); } }
            std::sort(yb.begin(), yb.end()); std::sort(yt.begin(), yt.end()); for (size_t i = 1; i < yb.size(); ++i) CHECK(yb[i] - yb[i - 1] > olp::BAR_H); for (size_t i = 1; i < yt.size(); ++i) CHECK(yt[i] - yt[i - 1] >= ogx::TXT_H); if (any && mx > 0) CHECK(big == mx); CHECK(!any || !yt.empty()); n += (int)yt.size(); }
        CHECK(n > 3000); const auto all = [](int, int, int, int) { return true; }; const auto one = [](int l, int t, int r, int b) { return std::vector<std::vector<int> >{ { l, t, r, b } }; };
        CHECK(!ogx::column(ogx::Feed(), 0, [](double) { return 100; }, all, 1, 22, 700, 0, one).ok && !ogx::column(pf("PZNG|44040|2026-12-24|7463:5"), 0, [](double) { return 100; }, all, 1, 22, 90, 0, one).ok); }
    // ---- the plugin on the ES chart: 11 AM, 3:10 PM, 8 AM
    const std::string root = "opfgex_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/";
    for (const auto& hm : { std::make_pair(11, 0), std::make_pair(15, 10), std::make_pair(8, 0) }) { clockAt(hm.first, hm.second); const bool open = hm.first == 11; owMemAll().clear(); std::remove(owMemPath("ES").c_str());
        int ny = 0; const long long nk = opfNowKey(ny); long long tH = 0; const std::string base = moved("fx/spx_es_1222.csv", "ES", true, tH); const size_t ins = base.find("\r\n", base.rfind("\r\nOV") + 2) + 2;
        std::vector<double> ks; { const size_t i = base.find("OVK|"); ovl::splitNums(base.substr(i + 4, base.find_first_of("\r\n", i) - i - 4), ks, 200); }
        auto row = [&](long long t) { std::time_t tt = (std::time_t)t; struct tm c; gmtime_r(&tt, &c); char h[64]; std::snprintf(h, sizeof h, "PZNG|%lld|%04d-%02d-%02d|", t % 86400, c.tm_year + 1900, c.tm_mon + 1, c.tm_mday); std::string s = h; for (size_t i = 0; i < ks.size(); ++i) { char q[48]; std::snprintf(q, sizeof q, "%s%.2f:%.1f", i ? "," : "", ks[i], (i % 3 ? -1000.0 : 700.0) * (double)(i + 1)); s += q; } return s + "\r\n"; };
        auto write = [&](const std::string& more) { put(flex + "LRA-Dealer-ES.csv", base.substr(0, ins) + more + base.substr(ins)); }; auto again = [&](cppExtension* x, mock::Host& h, OPState* o) { o->liveMs = o->wMs = o->checkMs = o->statusMs = o->gMs = -100000; o->stamp = -2; cyc(x, h); cyc(x, h); };
        write(""); mock::Host es; chart(es, "ESH7", "ES", 7343.5, 7386.75, 7370.5, tH, nk); es.paneRight = 1200; cppExtension* x = CreateExtension(); mock::current = &es; x->setup(); x->init(); cyc(x, es); cyc(x, es); OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(S && S->out.ok); if (!S) return 1;
        auto rect = [&]() { std::string v; bb::Rect r; r.l = r.r = -1; if (bb::bbGet(bb::key("LRA_OPC_", es.symbol, es.seconds, es.chart), v) && !v.empty()) bb::decBanner(v, -1, r); return r; }; const int L0 = (int)es.paneLeft + 1, cw = olp::colW(S->out); auto psx = [&]() { const mock::Draw* d = at(es, "PS"); return d ? tx(*d) : -1; };
        const int x0 = psx(); CHECK(x0 > 0 && !at(es, "GEX") && rect().l == L0 && rect().r == L0 + cw && S->gWhy == "no net GEX in the file"); 
        write(row(nk - 60)); again(x, es, S); std::printf("  %d:%02d gex %s, %s, column %s\n", hm.first, hm.second, S->gOn ? "on" : S->gWhy.c_str(), ogx::statusText(S->G).c_str(), S->gDraw.c_str());
        auto hdr = [&]() { return at(es, "GEX") ? (unsigned)at(es, "GEX")->color & 0xFFFFFF : 0u; };
        if (!open) {   // (3.8.1) after the close and before the open: the last closing reading bright, an older one dim, a week old nothing
            if (hm.first == 8) { long long q = nk / 86400 - 1; while (!ovl::tradeDay(q)) --q; write(row(q * 86400 + 36000)); again(x, es, S); CHECK(at(es, "GEX") && hdr() == olp::C_MUT && S->gOn == 1 && S->gWhy == "from before the last close"); write(row(q * 86400 + 57540)); again(x, es, S); }
            CHECK(at(es, "GEX") && hdr() == olp::C_TXT && S->gOn == 2 && S->gWhy == "last reading (closed)" && psx() == x0 + ogx::W + 1); write(row(nk - 7 * 86400)); again(x, es, S); CHECK(!at(es, "GEX") && psx() == x0 && S->gOn == 0);
            mock::current = &es; x->destroy(); delete static_cast<OptionsProfile*>(x); continue; }
        CHECK(at(es, "GEX") && psx() == x0 + ogx::W + 1 && rect().l == L0 && rect().r == L0 + ogx::W + 1 + cw && S->gDraw.compare(0, 3, "ok ") == 0);   // the profile right of it; one block for the others, from the pane's edge (Price Wave's RS box asks for that)
        // every bar and number at its strike, in the colour of its sign; none under the profile
        {   int nb = 0, nt = 0; std::map<int, std::pair<std::string, unsigned> > want; for (size_t i = 0; i < ks.size(); ++i) { mock::current = &es; const int qy = PX::y((int)es.bars.size() - 1, ks[i]); const double v = (i % 3 ? -1.0 : 0.7) * (double)(i + 1); want[qy] = std::make_pair(ogx::numText(v), v > 0 ? olp::C_PUT : olp::C_CALL); }
            for (const auto& d : es.draws) { if (d.type == "text" && d.x == L0 + ogx::W - ogx::PAD_R) { CHECK(want.count(d.y + 5) && want[d.y + 5].first == d.text && ((unsigned)d.color & 0xFFFFFF) == want[d.y + 5].second); ++nt; } if (d.type == "box" && d.x == L0 + ogx::BAR_X && d.b - d.y == ogx::BAR_H) { CHECK(want.count(d.y + ogx::BAR_H / 2) && ((unsigned)d.color & 0xFFFFFF) == want[d.y + ogx::BAR_H / 2].second); ++nb; } }
            CHECK(nb >= 8 && nt >= 8 && nb >= nt); std::printf("  bars %d numbers %d of %zu strikes\n", nb, nt, ks.size()); }
        if (argc > 1) { std::ofstream f(argv[1]); for (const auto& d : es.draws) f << d.type << "\t" << d.x << "\t" << d.y << "\t" << d.r << "\t" << d.b << "\t" << (unsigned long)d.color << "\t" << d.width << "\t" << d.fsize << "\t" << d.fstyle << "\t" << d.text << "\n"; }
        S->statusMs = -100000; cyc(x, es);
        { std::stringstream ss; ss << std::ifstream((flex + "OptionsProfile.status-ES-180-ESH7.txt").c_str()).rdbuf(); CHECK(ss.str().find("GEX,1.2.0,on,live,") != std::string::npos && ss.str().find("lsOptionsProfile 3.9.0") != std::string::npos); }
        // old, broken, gone, too narrow, the calendar above: back to the edge, or lower
        write(row(nk - 800)); again(x, es, S); CHECK(at(es, "GEX") && hdr() == olp::C_MUT && psx() == x0 + ogx::W + 1 && S->gWhy == "old 13 min"); write(row(nk - 60)); again(x, es, S); CHECK(hdr() == olp::C_TXT); write("PZNG|1|2026-12-24|7463:5,x\r\n"); again(x, es, S); CHECK(!at(es, "GEX") && psx() == x0 && S->out.ok); write(row(nk - 60)); again(x, es, S); CHECK(at(es, "GEX"));
        es.paneRight = L0 + ogx::W + 1 + cw + 1 + owl::W + 319; again(x, es, S); CHECK(!at(es, "GEX") && psx() == x0 && S->gDraw == "pane too narrow"); es.paneRight += 1; again(x, es, S); CHECK(at(es, "GEX") && psx() == x0 + ogx::W + 1); es.paneRight = 1200;
        { bb::Rect ec; ec.l = 0; ec.t = 0; ec.r = 200; ec.b = 120; bb::bbSet(bb::key("LRA_ECR_", "ESH7", 180, "ES3"), bb::encBanner(opfNowMs(), ec)); again(x, es, S); CHECK(at(es, "GEX") && at(es, "GEX")->y == 122 + 10 - 5 && rect().t == 122); for (const auto& d : es.draws) if (d.x < L0 + ogx::W && d.type != "line") CHECK(d.y >= 122); bb::bbSet(bb::key("LRA_ECR_", "ESH7", 180, "ES3"), std::string()); again(x, es, S); }
        // the row goes stale with nothing new in the file: the column goes dim by itself
        { const long long g0 = g_off; clockAt(11, 13); S->gMs = -100000; cyc(x, es); CHECK(at(es, "GEX") && hdr() == olp::C_MUT); g_off = g0; clockAt(11, 0); S->gMs = -100000; cyc(x, es); CHECK(hdr() == olp::C_TXT); }
        // (3.9.0) NQ takes the same row (NDX's Prism, a reading every 10 minutes): bright up to 25 minutes, then dim
        { std::string t = moved("fx/spx_es_1222.csv", "NQ", true, tH); const size_t i = t.find("\r\n", t.rfind("\r\nOV") + 2) + 2; auto w2 = [&](const std::string& more) { put(flex + "LRA-Dealer-NQ.csv", t.substr(0, i) + more + t.substr(i)); };
          w2(row(nk - 1500)); mock::Host nq; chart(nq, "NQH7", "NQ", 7343.5, 7386.75, 7370.5, tH, nk); nq.paneRight = 1200; mock::current = &nq; cyc(x, nq); cyc(x, nq); OPState* N = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(N && N != S); if (!N) return 1;
          CHECK(at(nq, "GEX") && N->gOn == 2 && N->gWhy == "live" && ((unsigned)at(nq, "GEX")->color & 0xFFFFFF) == olp::C_TXT); w2(row(nk - 1560)); again(x, nq, N); CHECK(at(nq, "GEX") && N->gOn == 1 && N->gWhy == "old 26 min" && ((unsigned)at(nq, "GEX")->color & 0xFFFFFF) == olp::C_MUT);
          w2(""); again(x, nq, N); CHECK(!at(nq, "GEX") && N->gOn == 0 && N->gWhy == "no net GEX in the file" && N->N.gex.size() == N->H.k.size());   // never the regular model in its place
          mock::current = &nq; x->destroy(); mock::current = &es; cyc(x, es); CHECK(at(es, "GEX")); }
        // the others: MenthorQ's regular net GEX of the volume bars' grid (OVG), the market makers' row does not count there; off with the grid
        for (const char* mk : { "GC", "CL", "HG", "NG", "EU" }) { std::string t = moved("fx/spx_es_1222.csv", mk, true, tH); const size_t i = t.find("\r\n", t.rfind("\r\nOV") + 2) + 2; const std::string file = flex + "LRA-Dealer-" + mk + ".csv", sy = std::string(!std::strcmp(mk, "EU") ? "6E" : mk) + "H7"; put(file, t.substr(0, i) + row(nk - 60) + t.substr(i));
          mock::Host o; chart(o, sy.c_str(), mk, 7343.5, 7386.75, 7370.5, tH, nk); o.paneRight = 1200; mock::current = &o; cyc(x, o); cyc(x, o); OPState* N = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(N && N != S); if (!N) return 1;
          std::printf("  %s (%s) gex %s, %s\n", mk, N->mkt.c_str(), N->gWhy.c_str(), ogx::statusText(N->G).c_str()); CHECK(N->mkt == mk && at(o, "GEX") && N->gOn == 2 && N->gWhy == "regular model" && N->G.t == N->N.t);
          { int nt = 0; std::map<int, std::pair<std::string, unsigned> > want; for (size_t q = 0; q < N->N.gex.size(); ++q) { const double v = N->N.gex[q] / 1e6; if (std::fabs(v) >= 0.0005) { mock::current = &o; want[PX::y((int)o.bars.size() - 1, N->H.k[q] + N->off)] = std::make_pair(ogx::numText(v), v > 0 ? olp::C_PUT : olp::C_CALL); } }
            for (const auto& d : o.draws) if (d.type == "text" && d.x == L0 + ogx::W - ogx::PAD_R) { CHECK(want.count(d.y + 5) && want[d.y + 5].first == d.text && ((unsigned)d.color & 0xFFFFFF) == want[d.y + 5].second); ++nt; } CHECK(nt >= 6); }
          { std::string g = t; size_t a; while ((a = g.find("\r\nOVG|")) != std::string::npos) g.erase(a, g.find("\r\n", a + 2) - a); put(file, g); again(x, o, N); CHECK(!at(o, "GEX") && N->gWhy == "no net GEX in the file"); }
          // (review) a net GEX row over 15 minutes behind the volume is not drawn as the current one; the width asks for the 30 min | Day column only where there is one
          { std::string g = t; size_t a = 0; while ((a = g.find("\r\nOVG|", a)) != std::string::npos) { const size_t b = g.find('|', a + 6); const long long so = std::atoll(g.c_str() + a + 6); const std::string n = std::to_string(so - 1000); g.replace(a + 6, b - a - 6, n); a += 6; } put(file, g); again(x, o, N); CHECK(!at(o, "GEX") && N->gWhy == "no net GEX in the file"); }
          { put(file, t); const bool two = !std::strcmp(mk, "GC") || !std::strcmp(mk, "CL"); const int need = L0 + ogx::W + 1 + olp::colW(N->out) + 1 + (two ? owl::W : 0) + 320; o.paneRight = need - 1; again(x, o, N); CHECK(!at(o, "GEX") && N->gDraw == "pane too narrow"); o.paneRight = need; again(x, o, N); CHECK(at(o, "GEX") != nullptr); }
          mock::current = &o; x->destroy(); }
        mock::current = &es; cyc(x, es); CHECK(at(es, "GEX"));
        mock::current = &es; x->destroy(); delete static_cast<OptionsProfile*>(x); }
    std::printf("%d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
