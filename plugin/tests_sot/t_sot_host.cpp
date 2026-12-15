// tests_sot/t_sot_host.cpp (2026-12-13, lsSOT 1.0.0; 1.1.0 2026-12-14 + Momentum; 1.2.0 + Momentum 80 red, 40 green, 1 px) - the IRT host on the mock SDK (tests_sot/mock/irtsdk.h), real ES / NQ candles:
// no settings rows; the pane draws one bar per visible thrust (blue up above, red down below the zero line) at the engine's values; bars fed
// one at a time (the forming candle dynamic) end where a straight run on every candle ends; a shorter / replaced history starts again; the
// mouse picks the box's candle; scale() = +-1.25 x the biggest visible thrust; the status file; destroy releases the chart state (ASan).
// Build: g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -DPC_TEST_CURSOR -Imock -I.. -I<plugin> t_sot_host.cpp -o th && ./th es_1201.csv
#include "mock/irtsdk.h"
namespace mock { Host* current = nullptr; }
namespace pc { int test_cx = 0, test_cy = 0; bool test_ok = true; }
#include "../Sot.cpp"
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static int fails = 0, checks = 0;
static void ok(bool c, const std::string& m) { ++checks; if (!c) { ++fails; std::printf("FAIL %s\n", m.c_str()); } }
static std::string slurp(const std::string& p) { std::ifstream f(p); std::stringstream s; s << f.rdbuf(); return s.str(); }
struct Fx { std::vector<RTDATE> t; std::vector<float> f[4]; std::vector<unsigned long> v; };
static Fx load(const char* p) { Fx X; std::ifstream f(p); std::string l; while (std::getline(f, l)) { std::stringstream s(l); long long t; double o, h, lo, c, v; char k;
    if (!(s >> t >> k >> o >> k >> h >> k >> lo >> k >> c >> k >> v)) continue; X.t.push_back((RTDATE)t); X.f[0].push_back((float)o); X.f[1].push_back((float)h); X.f[2].push_back((float)lo); X.f[3].push_back((float)c); X.v.push_back((unsigned long)v); } return X; }
static void setBars(mock::Host& H, const Fx& X, int n) { H.t.assign(X.t.begin(), X.t.begin() + n); for (int a = 0; a < 4; ++a) H.f[a].assign(X.f[a].begin(), X.f[a].begin() + n); H.vol.assign(X.v.begin(), X.v.begin() + n); H.first = std::max(0, n - 150); }
int main(int argc, char** argv) {
    const char* fx = argc > 1 ? argv[1] : "es_1201.csv"; const Fx X = load(fx); const int N = (int)X.t.size();
    char tmpl[] = "/tmp/sot_host_XXXXXX"; const std::string home = mkdtemp(tmpl); setenv("USERPROFILE", home.c_str(), 1);
    mkdir((home + "/InvestorRT").c_str(), 0700); mkdir((home + "/InvestorRT/rtx").c_str(), 0700); mkdir((home + "/InvestorRT/rtx/lsFlexLevels").c_str(), 0700);
    mock::Host H; H.paneB = 200; setBars(H, X, N);
    mock::current = &H; mock::declared.clear(); cppExtension* x = CreateExtension(); x->setup(); LsSOT* me = static_cast<LsSOT*>(x);
    ok(mock::declared.empty() && H.paramVersion == 1, "no settings rows, parameter version 1");
    // the engine straight on every candle (the last one = the forming candle)
    std::vector<sot::Bar> A; for (int i = 0; i < N; ++i) { sot::Bar b; b.t = 0; b.o = X.f[0][i]; b.h = X.f[1][i]; b.l = X.f[2][i]; b.c = X.f[3][i]; A.push_back(b); }
    const std::vector<sot::Th> TT = sot::thrusts(sot::pivots(A, true));
    x->calc(0); H.drawn.clear(); x->draw();
    int vis = 0; for (const sot::Th& t : TT) if (t.bar >= H.first && t.bar <= N - 1) ++vis;
    int ub = 0, db = 0, labels = 0; for (const auto& p : H.drawn) { if (p.k == 'F' && p.col == sot::C_UPB) ++ub; if (p.k == 'F' && p.col == sot::C_DNB) ++db; if (p.k == 'T' && p.text.size() && p.text.back() == 'x') ++labels; }
    ok(ub + db == vis && vis > 0, "one bar per visible thrust (" + std::to_string(ub) + " up + " + std::to_string(db) + " down, " + std::to_string(vis) + " thrusts)");
    ok(labels == 0, "(1.0.2) no ratio labels drawn (" + std::to_string(labels) + ")");
    SOTState* S = me->slot_.get(me, false);
    bool same = S && S->T.size() == TT.size(); for (size_t i = 0; same && i < TT.size(); ++i) same = S->T[i].bar == TT[i].bar && S->T[i].pts == TT[i].pts;
    ok(same, "the chart's thrusts = the engine on every candle (" + std::to_string(TT.size()) + ")");
    std::string st = slurp(home + "/InvestorRT/rtx/lsFlexLevels/Sot.status-ES-180.txt");
    ok(st.find("MOM,close - close 40 candles back, 3-candle simple average, green,") != std::string::npos && st.find("MOM80,close - close 80 candles back, 3-candle simple average, red,") != std::string::npos, "(1.2.0) status MOM + MOM80 lines");
    { int Lg = 0, Lr = 0, other = 0, cont = 1; std::string lab, lab8; int prevCol = -1;
      for (const auto& p : H.drawn) { if (p.k == 'L') { if (p.col == (COLOR)sot::C_MOM && p.w == 1) ++Lg; else if (p.col == (COLOR)sot::C_MOM80 && p.w == 1) ++Lr; else ++other;
            if ((int)p.col != prevCol && prevCol == (int)sot::C_MOM) cont = 0;   // the green line comes after the whole red line, never back to red
            prevCol = (int)p.col; }
          if (p.k == 'T' && p.text.rfind("Mom 40 (3) ", 0) == 0) lab = p.text; if (p.k == 'T' && p.text.rfind("Mom 80 (3) ", 0) == 0) lab8 = p.text; }
      const std::vector<double> MM = sot::momentum(A), M8 = sot::momentum(A, sot::MOM80_N); int want = 0, want8 = 0;
      for (int i = std::max(1, H.first + 1); i <= N - 1; ++i) { if (std::isfinite(MM[(size_t)i]) && std::isfinite(MM[(size_t)i - 1])) ++want; if (std::isfinite(M8[(size_t)i]) && std::isfinite(M8[(size_t)i - 1])) ++want8; }
      ok(Lg == want && Lr == want8 && Lg > 0 && Lr > 0 && other == 0 && cont, "(1.2.0) Momentum: one green and one red 1 px segment per visible candle pair, red first (" + std::to_string(Lg) + "/" + std::to_string(want) + " " + std::to_string(Lr) + "/" + std::to_string(want8) + ")");
      ok(!lab.empty() && !lab8.empty(), "(1.2.0) both value labels drawn (" + lab + " / " + lab8 + ")");
      // the green line starts on its own at the left (a new start per colour), never joined to the red line's end at the right
      { int fg = -1, lr = -1; for (size_t i = 0; i < H.drawn.size(); ++i) { const auto& b = H.drawn[i]; if (b.k != 'L') continue; if (b.col == (COLOR)sot::C_MOM && fg < 0) fg = (int)i; if (b.col == (COLOR)sot::C_MOM80) lr = (int)i; }
        ok(fg > lr && lr >= 0 && H.drawn[(size_t)fg].x0 < H.drawn[(size_t)lr].x1 - 100, "(1.2.0) the green line starts on its own (x " + std::to_string(fg >= 0 ? H.drawn[(size_t)fg].x0 : -1) + " vs the red end " + std::to_string(lr >= 0 ? H.drawn[(size_t)lr].x1 : -1) + ")"); }
      ok(H.penW == 1 && H.pen == (COLOR)sot::C_BOXLN, "(review) the line pen is reset after the lines"); }
    {   // (review) the forming candle's close moves inside its range: the live Momentum value follows (no stale line end / label)
        SOTState* S1 = me->slot_.get(me, false); Fx Y = X; const int f = N - 1; const double h = Y.f[1][f], l = Y.f[2][f];
        Y.f[3][f] = (float)(l + (h - l) * (Y.f[3][f] > (h + l) / 2 ? 0.1 : 0.9)); setBars(H, Y, N); x->calc(0); H.drawn.clear(); x->draw();
        std::vector<sot::Bar> A2 = A; A2.back().c = Y.f[3][f]; const double want = sot::momentumAt(A2, N - 1);
        std::string lab; for (const auto& p : H.drawn) if (p.k == 'T' && p.text.rfind("Mom 40 (3) ", 0) == 0) lab = p.text;
        ok(S1 && std::fabs(S1->mom.back() - want) < 1e-6, "(review) a close-only change updates the live value (" + std::to_string(S1 ? S1->mom.back() : 0) + " / " + std::to_string(want) + ")");
        ok(lab.empty() || lab == "Mom 40 (3) " + sot::fmtMom(want, 0.25), "(review) the label shows it (" + lab + ")");
        const double want8 = sot::momentumAt(A2, N - 1, sot::MOM80_N); std::string lab8; for (const auto& p : H.drawn) if (p.k == 'T' && p.text.rfind("Mom 80 (3) ", 0) == 0) lab8 = p.text;   // (1.2.0)
        ok(S1 && std::fabs(S1->mom80.back() - want8) < 1e-6 && (lab8.empty() || lab8 == "Mom 80 (3) " + sot::fmtMom(want8, 0.25)), "(1.2.0) the live Momentum 80 value and label follow too (" + lab8 + ")");
        setBars(H, X, N); x->calc(0); }
    ok(st.find("VERSION,SOT 1.2.0") != std::string::npos && st.find("THRUSTS," + std::to_string(TT.size())) != std::string::npos && st.find("TH,") != std::string::npos, "status file");
    // the box: nothing hovered = the latest thrust; a hovered candle = the latest at or before it
    auto boxLine = [&]() { for (const auto& p : H.drawn) if (p.k == 'T' && (p.text.rfind("Up thrust", 0) == 0 || p.text.rfind("Down thrust", 0) == 0)) return p.text; return std::string(); };
    const std::string live = boxLine(); ok(live.rfind(TT.back().side > 0 ? "Up thrust" : "Down thrust", 0) == 0, "box: the latest thrust (" + live + ")");
    const sot::Th& mid = TT[TT.size() - 4]; RTX_EVENT ev; std::memset(&ev, 0, sizeof ev); ev.type = E_MOUSE_MOVE; ev.v.mouse.bar = mid.bar + 1; ev.v.mouse.h = 300; ev.v.mouse.v = 100;
    pc::test_cx = 1300; pc::test_cy = 600; pc::test_ok = true;   // the pane sits at screen (1000, 500)
    const int inv0 = H.invalidates; ok(me->mouse(&ev) == RTX_FAIL, "mouse event never swallowed"); ok(H.invalidates == inv0 + 1, "hover change redraws");
    H.drawn.clear(); x->draw(); const std::string hv = boxLine();
    const sot::Th* exp = nullptr; for (const sot::Th& t : TT) if (t.bar <= mid.bar + 1) exp = &t;
    ok(exp && hv.rfind(exp->side > 0 ? "Up thrust" : "Down thrust", 0) == 0 && hv != live, "box: the hovered candle's latest thrust (" + hv + ")");
    x->calc(0); H.drawn.clear(); x->draw(); ok(boxLine() == hv, "cursor still over the pane: the box stays on the hovered candle");
    pc::test_cx = 1000 + 1700; H.drawn.clear(); x->draw(); ok(boxLine() == live, "cursor left the pane, no calc (weekend): draw alone goes back to the latest");
    pc::test_cx = 1300; ev.v.mouse.bar = 0; x->calc(0); setBars(H, X, N); H.drawn.clear(); me->mouse(&ev); x->draw();
    { bool none = false; for (const auto& p : H.drawn) if (p.k == 'T' && p.text == "No thrust yet") none = true; ok(none, "hovering before any thrust: no thrust"); }
    pc::test_cx = 1000 + 1700; H.drawn.clear(); x->draw();
    // scale
    double mn = 0, mxv = 0; me->scale(H.first, N - 1, &mn, &mxv); double big = 0; for (const sot::Th& t : TT) if (t.bar >= H.first) big = std::max(big, std::fabs(t.pts));
    ok(std::fabs(mxv - big * 1.25) < 1e-9 && std::fabs(mn + big * 1.25) < 1e-9, "scale = +-1.25 x the biggest visible thrust");
    me->scale(0, 2, &mn, &mxv); ok(mn == -1 && mxv == 1, "no thrust in range: +-1");
    // bars one at a time (the forming candle changing), then the full history: the same answer as one straight run
    x->destroy(); delete x; ok(H.userData == nullptr, "destroy released the state");
    mock::Host G; G.paneB = 200; mock::current = &G; mock::declared.clear(); x = CreateExtension(); x->setup(); me = static_cast<LsSOT*>(x);
    for (int n = 20; n <= N; n += 7) { setBars(G, X, n); x->calc(0); G.drawn.clear(); x->draw(); }
    setBars(G, X, N); x->calc(0); S = me->slot_.get(me, false);
    same = S && S->T.size() == TT.size(); for (size_t i = 0; same && i < TT.size(); ++i) same = S->T[i].bar == TT[i].bar && S->T[i].pts == TT[i].pts;
    ok(same, "fed bar by bar = one straight run");
    // the forming candle extends the last leg: its bar moves (dynamic)
    { Fx Y = X; const int f = N - 1; const bool upLeg = S && !S->P.empty() && S->P.back().side > 0;
      if (upLeg) Y.f[1][f] = *std::max_element(X.f[1].begin(), X.f[1].end()) + 10; else Y.f[2][f] = *std::min_element(X.f[2].begin(), X.f[2].end()) - 10;   // beyond everything: past the 2 pivots before it
      setBars(G, Y, N); x->calc(0); S = me->slot_.get(me, false);
      ok(S && !S->P.empty() && S->P.back().live && S->P.back().bar == f && !S->T.empty() && S->T.back().bar == f, "a forming candle beyond the leg = the dynamic pivot and a live thrust on it"); }
    // a shorter history (chart reloaded with fewer candles): starts again, no stale candles
    setBars(G, X, N / 2); x->calc(0); S = me->slot_.get(me, false);
    ok(S && S->all.size() == (size_t)(N / 2), "a shorter history starts again (" + std::to_string(S ? S->all.size() : 0) + ")");
    // a zero-price candle (a broken feed) is not a thrust: it is drawn as a flat candle at the last close
    { Fx Y = X; Y.f[1][N / 2] = 0; Y.f[2][N / 2] = 0; Y.f[0][N / 2] = 0; Y.f[3][N / 2] = 0; setBars(G, Y, N); x->calc(0); S = me->slot_.get(me, false);
      double big = 0; for (const sot::Th& t : S->T) big = std::max(big, std::fabs(t.pts)); double bigOk = 0; for (const sot::Th& t : TT) bigOk = std::max(bigOk, std::fabs(t.pts));
      ok(big <= bigOk * 1.5, "a zero-price candle makes no giant thrust (" + std::to_string(big) + " vs " + std::to_string(bigOk) + ")"); }
    // the tick as IRT hands it (a float): prices in the status file to the tick's decimals
    { mock::Host C; C.paneB = 200; C.tick = (double)0.01f; C.root = "CL"; C.sym = "CLG7"; setBars(C, X, N); for (auto& v : C.f) for (auto& q : v) q = q / 100.0f;   // CL-like prices
      mock::current = &C; mock::declared.clear(); cppExtension* y = CreateExtension(); y->setup(); y->calc(0); C.drawn.clear(); y->draw();
      const std::string sc = slurp(home + "/InvestorRT/rtx/lsFlexLevels/Sot.status-CL-180.txt"); bool clean = sc.find("TH,") != std::string::npos;
      size_t q = 0; while ((q = sc.find('.', q)) != std::string::npos) { size_t e = q + 1; while (e < sc.size() && isdigit((unsigned char)sc[e])) ++e; if (e - q - 1 > 2 && sc.compare(0, 0, "") == 0 && sc.rfind("ENGINE", q) < sc.rfind("TH,", q) ) clean = false; q = e; }
      bool boxOk = false; for (const auto& p : C.drawn) if (p.k == 'T' && (p.text.rfind("Up thrust", 0) == 0 || p.text.rfind("Down thrust", 0) == 0) && p.text.find("000") == std::string::npos) boxOk = true;
      ok(clean && boxOk, "a float tick (0.01f): 2 decimals in the status file and the box");
      y->destroy(); delete y; mock::current = &G; }
    // NaN candle does not break it
    { Fx Y = X; Y.f[1][N / 2] = NAN; Y.f[2][N / 2] = NAN; setBars(G, Y, N); x->calc(0); G.drawn.clear(); x->draw(); S = me->slot_.get(me, false); ok(S && !S->T.empty(), "a broken candle: still runs"); }
    x->destroy(); delete x; ok(G.userData == nullptr, "destroy released the state (2)");
    std::printf("t_sot_host %s: %d checks, %d failed\n", fx, checks, fails);
    return fails ? 1 : 0;
}
