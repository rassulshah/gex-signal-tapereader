// t_gex.cpp - lsOptionsProfile 3.11.0: the GEX / contracts column (3.8.0 - 3.10.1) and the mG tag are gone. With and without MenthorQ's net GEX row in the chart's file, on every market: the same picture, the profile at the pane's left edge.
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
int main()
{
    const std::string root = "opfgex_tmp"; mkdir(root.c_str(), 0755); for (const char* d : { "/InvestorRT", "/InvestorRT/rtx", "/InvestorRT/rtx/lsFlexLevels" }) mkdir((root + d).c_str(), 0755);
    setenv("USERPROFILE", root.c_str(), 1); const std::string flex = root + "/InvestorRT/rtx/lsFlexLevels/";
    for (const auto& hm : { std::make_pair(11, 0), std::make_pair(15, 10), std::make_pair(8, 0) }) { clockAt(hm.first, hm.second); const bool open = hm.first == 11; owMemAll().clear(); std::remove(owMemPath("ES").c_str());
        int ny = 0; const long long nk = opfNowKey(ny); long long tH = 0; const std::string base = moved("fx/spx_es_1222.csv", "ES", true, tH); const size_t ins = base.find("\r\n", base.rfind("\r\nOV") + 2) + 2;
        std::vector<double> ks; { const size_t i = base.find("OVK|"); ovl::splitNums(base.substr(i + 4, base.find_first_of("\r\n", i) - i - 4), ks, 200); }
        auto row = [&](long long t) { std::time_t tt = (std::time_t)t; struct tm c; gmtime_r(&tt, &c); char h[64]; std::snprintf(h, sizeof h, "PZNG|%lld|%04d-%02d-%02d|", t % 86400, c.tm_year + 1900, c.tm_mon + 1, c.tm_mday); std::string s = h; for (size_t i = 0; i < ks.size(); ++i) { char q[48]; std::snprintf(q, sizeof q, "%s%.2f:%.1f", i ? "," : "", ks[i], (i % 3 ? -1000.0 : 700.0) * (double)(i + 1)); s += q; } return s + "\r\n"; };
        auto write = [&](const std::string& more) { put(flex + "LRA-Dealer-ES.csv", base.substr(0, ins) + more + base.substr(ins)); }; auto again = [&](cppExtension* x, mock::Host& h, OPState* o) { o->liveMs = o->wMs = o->checkMs = o->statusMs = -100000; o->stamp = -2; cyc(x, h); cyc(x, h); };
        write(""); mock::Host es; chart(es, "ESH7", "ES", 7343.5, 7386.75, 7370.5, tH, nk); es.paneRight = 1200; cppExtension* x = CreateExtension(); mock::current = &es; x->setup(); x->init(); cyc(x, es); cyc(x, es); OPState* S = static_cast<OptionsProfile*>(x)->slot_.get(x, false); CHECK(S && S->out.ok); if (!S) return 1;
        auto rect = [&]() { std::string v; bb::Rect r; r.l = r.r = -1; if (bb::bbGet(bb::key("LRA_OPC_", es.symbol, es.seconds, es.chart), v) && !v.empty()) bb::decBanner(v, -1, r); return r; }; const int L0 = (int)es.paneLeft + 1, cw = olp::colW(S->out); auto psx = [&]() { const mock::Draw* d = at(es, "PS"); return d ? tx(*d) : -1; };
        // (3.11.0, Rassul 2026-12-25 09:24 CT "yes ,  lets just keep it simple") the net GEX row in the file changes nothing: no column, no mG tag, the profile at the pane's left edge
        auto pic = [&](mock::Host& h) { std::string q; for (const auto& d : h.draws) q += d.type + "|" + std::to_string(d.x) + "|" + std::to_string(d.y) + "|" + std::to_string(d.r) + "|" + std::to_string(d.b) + "|" + std::to_string((unsigned long)d.color) + "|" + d.text + "\n"; return q; };
        auto gamma = [&](mock::Host& h) { int q = 0; for (const auto& d : h.draws) if (d.text == "GEX" || d.text.compare(0, 3, "MM ") == 0 || d.text.find("mG") != std::string::npos) ++q; return q; };
        const int x0 = psx(); CHECK(x0 > 0 && gamma(es) == 0 && rect().l == L0 && rect().r == L0 + cw); again(x, es, S); const std::string p0 = pic(es); int tg = 0; for (const auto& d : es.draws) tg += d.text == "mV" || d.text == "mOI" || d.text == "mV,OI"; CHECK(tg >= 2);
        for (const std::string& r : { row(nk - 60), row(nk - 800), row(nk - 7 * 86400), std::string("PZNG|1|2026-12-24|7463:5,x\r\n"), std::string("PZNG|\r\n") }) { write(r); again(x, es, S); CHECK(S->out.ok && gamma(es) == 0 && psx() == x0 && rect().l == L0 && rect().r == L0 + cw && pic(es) == p0); }
        S->statusMs = -100000; cyc(x, es); { std::stringstream ss; ss << std::ifstream((flex + "OptionsProfile.status-ES-180-ESH7.txt").c_str()).rdbuf(); CHECK(ss.str().find("GEX,off") != std::string::npos && ss.str().find("lsOptionsProfile 3.14.0") != std::string::npos); }
        if (open) for (const char* mk : { "NQ", "GC", "CL" }) {   // the other markets: the regular model's column is gone too
            const std::string t = moved("fx/spx_es_1222.csv", mk, true, tH); put(flex + "LRA-Dealer-" + mk + ".csv", t); mock::Host h; chart(h, (std::string(mk) + "H7").c_str(), mk, 7343.5, 7386.75, 7370.5, tH, nk); h.paneRight = 1200; mock::current = &h; cyc(x, h); cyc(x, h); OPState* N = static_cast<OptionsProfile*>(x)->slot_.get(x, false);
            CHECK(N && N != S && N->out.ok && gamma(h) == 0); int left = 9999; for (const auto& d : h.draws) if (d.type == "box") left = std::min(left, d.x); CHECK(left <= L0 + 6); mock::current = &h; x->destroy(); }
        mock::current = &es; cyc(x, es); x->destroy(); delete static_cast<OptionsProfile*>(x); std::printf("  %d:%02d no gamma, %zu draws\n", hm.first, hm.second, es.draws.size()); }
    std::printf("%d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
