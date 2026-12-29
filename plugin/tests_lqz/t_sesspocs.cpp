// t_sesspocs.cpp - SessPocs.h 1.0.0: the prior session's POC / LPoc of the session chart's file (sess_es_1229.csv = his ES file of 2026-12-29 3:47 PM, sess_nq_1228.csv = NQ, closed since Dec 24)
// g++ -std=c++17 -fsanitize=address,undefined -I.. t_sesspocs.cpp
#include "SessPocs.h"
#include <cstdio>
#include <random>
static int P = 0, F = 0; static void ck(bool c, const std::string& n) { if (c) ++P; else { ++F; std::printf("FAIL %s\n", n.c_str()); } }
static std::string rd(const char* p) { std::ifstream f(p, std::ios::binary); return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()); }
static const long long D29 = 1798502400;   // Dec 29, 0:00
static const spc::Pk* get(const std::vector<spc::Pk>& A, const char* n, long long t0) { for (const spc::Pk& p : A) if (p.nm == n && p.t0 == t0) return &p; return nullptr; }
// the file as it stood at t (minutes of Dec 29): the day's London lines
static std::string made(const char* state, long long to, const std::string& rows, int n) { return "SLN1|ES|ESH7|1798477200|" + std::to_string(to) + "|" + state + "|5.75\n" + rows + "END|" + std::to_string(n) + "\n"; }
int main() {
    const std::string es = rd("sess_es_1229.csv"); const lln::File f = lln::parse(es, "ES", true); ck(f.ok, "his file: " + f.why); const std::vector<spc::Pk> A = spc::all(f);
    const spc::Pk* q = get(A, "LnPoc", D29 + 30600); ck(q && q->px == 7478 && q->t1 == D29 + 54000 && q->poc && !q->on, "London's POC 7478 from 8:30 AM to 3:00 PM, also after price came to it"); q = get(A, "LnLPoc", D29 + 30600); ck(q && q->px == 7480 && q->lots == 118 && q->t1 == D29 + 54000, "London's LPoc 7480 (118) all day: never reached");
    q = get(A, "ALPoc", D29 + 7200); ck(q && q->px == 7467, "Asia's LPoc 7467"); q = get(A, "APoc", D29 + 7200); ck(q && q->px == 7471 && q->t1 == D29 + 30600, "Asia's POC 7471 through London");
    std::vector<spc::Pk> N = spc::now(A); ck(N.size() == 2 && N[0].nm == "DyPoc" && N[0].px == 7477.25 && N[1].nm == "DyLPoc" && N[1].px == 7460.5, "at 3:47 PM: the day's, named DyPoc / DyLPoc");
    ck(spc::whyNot(f, "ESH7", f.to + 60).empty() && !spc::whyNot(f, "ESM7", f.to + 60).empty() && !spc::whyNot(f, "ESH7", f.to + 1000).empty(), "another contract, orders 16 minutes old: not used"); int on = 0; for (const auto& p : A) on += p.on; ck(on == 2, "only the last session's stand"); for (const auto& p : A) ck(p.t1 == 0 || p.t1 > p.t0, "from before to");
    // 9:36 AM: London's stand, its POC touched already
    const std::string lon = "L|0|7471|1331|APoc|1798509600|1798515560|swept|V\nL|1|7467|78|LPoc|1798509600|1798533000|rest|P\nL|0|7478|848|LnPoc|1798533000|1798534700|swept|V\nL|0|7480|118|LPoc|1798533000|1798536960|rest|P\n";
    { const lln::File g = lln::parse(made("live", D29 + 34560, lon, 4), "ES", true); const auto M = spc::now(spc::all(g)); ck(g.ok && M.size() == 2 && M[0].nm == "LnPoc" && M[1].nm == "LnLPoc" && M[1].lots == 118, "9:36 AM: LnPoc 7478 and LnLPoc 7480"); }
    for (const char* e : { "swept", "pulled" }) { std::string r = lon; const size_t i = r.rfind("1798536960|rest"); r.replace(i, 15, std::string("1798535000|") + e); const auto B = spc::all(lln::parse(made("live", D29 + 34560, r, 4), "ES", true)); const auto M = spc::now(B); ck(M.size() == 1 && M[0].nm == "LnPoc", std::string("its orders ") + e + ": the LPoc goes, the POC stays"); const spc::Pk* w = get(B, "LnLPoc", D29 + 30600); ck(w && w->t1 == 1798535000 && w->taken == (std::string(e) == "swept"), "its line ended there"); }
    {   // pulled, then new orders at another price: the line goes on from there, still London's
        const std::string r = lon.substr(0, lon.rfind("L|0|7480")) + "L|0|7480|118|LPoc|1798533000|1798535000|pulled|P\nL|0|7483|90|LPoc|1798535000|1798536960|rest|P\n"; const auto M = spc::now(spc::all(lln::parse(made("live", D29 + 34560, r, 5), "ES", true))); ck(M.size() == 2 && M[1].nm == "LnLPoc" && M[1].px == 7483, "a new one after a pull keeps London's name"); }
    ck(!spc::whyNot(lln::parse(rd("sess_nq_1228.csv"), "NQ", true), "NQH7", D29 + 34560).empty(), "NQ's file, closed since Dec 24: not used on Dec 29"); { const auto B = spc::all(lln::parse(rd("sess_nq_1228.csv"), "NQ", true)); ck(B.size() >= 10, "its past ones are read: " + std::to_string(B.size())); }
    ck(spc::whyNot(lln::parse(made("closed", D29 + 57570, lon, 4), "ES", true), "ESH7", D29 + 61000).empty() && !spc::whyNot(lln::parse(made("closed", D29 + 57570, lon, 4), "ES", true), "ESH7", D29 + 61200 + 1000).empty(), "a closed file holds until the next session has run 15 minutes");
    ck(spc::all(lln::File()).empty() && spc::now({}).empty(), "no file: none"); ck(spc::isName("LnLPoc") && !spc::isName("LPoc") && !spc::isName("DPoc") && spc::isL("ALPoc") && !spc::isL("APoc"), "names");
    // a Sell whose swing went through London's POC: Dec 29, the 8:39 - 8:48 candles
    { const auto B = spc::all(lln::parse(made("live", D29 + 34560, lon, 4), "ES", true)); struct C { long long t; double l, h; }; const std::vector<C> K = { { D29 + 31140, 7474.75, 7479.5 }, { D29 + 31320, 7475, 7479 }, { D29 + 31500, 7474.25, 7479.5 }, { D29 + 31680, 7472.25, 7478 } };
        const auto each = [&](const std::function<void(long long, double, double)>& g) { for (const C& c : K) g(c.t, c.l, c.h); }; double px = 0; ck(spc::swept(B, -1, .25, 7472.5, 180, each, px) == "LnPoc" && px == 7478, "Sell at 8:48: LnPoc"); ck(spc::swept(B, -1, .25, 7478.5, 180, each, px).empty(), "a close above it: no"); ck(spc::swept(B, 1, .25, 7479, 180, each, px) == "LnPoc", "Buy: went under it, closed over it");
        const std::vector<C> K2 = { { D29 + 30600, 7467.75, 7481 } }; ck(spc::swept(B, -1, .25, 7469.25, 180, [&](const std::function<void(long long, double, double)>& g) { for (const C& c : K2) g(c.t, c.l, c.h); }, px) == "APoc" && px == 7471, "the candle that ends with London at 8:30: Asia's POC, not yet London's"); 
        const std::vector<C> K3 = { { D29 + 31140, 7474, 7480 } }; ck(spc::swept(B, -1, .25, 7475, 180, [&](const std::function<void(long long, double, double)>& g) { for (const C& c : K3) g(c.t, c.l, c.h); }, px) == "LnPoc", "touched to the tick is not past it: 7480 itself no, 7478 yes"); }
    // garbage never crashes
    std::mt19937 g(7); for (int i = 0; i < 20000; ++i) { std::string t = es; const int n = 1 + (int)(g() % 6); for (int k = 0; k < n; ++k) t[g() % t.size()] = (char)(g() % 96 + 32); const auto B = spc::all(lln::parse(t, "ES", true)); const auto M = spc::now(B); if (M.size() > 2) ck(false, "fuzz"); } ck(true, "fuzz");
    std::printf(F ? "FAILED: %d pass, %d fail\n" : "ALL PASS: %d pass, %d fail\n", P, F); return F ? 1 : 0; }
