// t_mfi_host.cpp (2026-12-13, lsMFI 1.10.0 / SweepDivHost 1.1.0) - the MFI settings on the mock SDK (mock_mfi/irtsdk.h):
// the three rows and parameter version 2; each copy draws from ITS OWN set (two MFIs on one chart, different colour + smoothing, own files);
// IRT's layout packed or aligned (the 10-byte retry); blank / refused / out-of-range sets = the defaults with the reason; parmsInit saves the
// defaults for version 1 only; the window copy fills only when it holds no valid set and never saves; a change of smoothing restarts the run
// with its own record; destroy releases everything (ASan).
// (review fixes, SweepDivHost 1.1.1) a change made right after a calc shows on the next calc / draw (no 1 s throttle; no sleeps here);
// copies differing only in colour write different status files; the file a copy leaves is marked SUPERSEDED; a refused read between good
// reads keeps the copy's set (no reset). Each mock::Host is one indicator copy; copies "on one chart" share the chart's symbol / bar size.
// Build: g++ -std=c++17 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror -Wno-misleading-indentation -Imock_mfi -I.. -I<plugin> t_mfi_host.cpp -o th && ./th
#include "mock_mfi/irtsdk.h"
namespace mock { Host* current = nullptr; }
#include "../MoneyFlow.cpp"
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static int fails = 0, checks = 0;
static void ok(bool c, const std::string& m) { ++checks; if (!c) { ++fails; std::printf("FAIL %s\n", m.c_str()); } }
static std::string slurp(const std::string& p) { std::ifstream f(p); std::stringstream s; s << f.rdbuf(); return s.str(); }
static bool has(const std::string& t, const std::string& k) { return t.find(k) != std::string::npos; }
static void bars(mock::Host& H, const char* path) {
    std::ifstream f(path); std::string l; while (std::getline(f, l)) { std::stringstream s(l); long long t; double o, h, lo, c, v; char k;
        if (!(s >> t >> k >> o >> k >> h >> k >> lo >> k >> c >> k >> v)) continue; H.t.push_back((RTDATE)t); H.f[0].push_back((float)o); H.f[1].push_back((float)h); H.f[2].push_back((float)lo); H.f[3].push_back((float)c); H.vol.push_back((unsigned long)v); }
    H.first = std::max(0, (int)H.t.size() - 150);
}
struct Ind { mock::Host H; cppExtension* x = nullptr; };
static void make(Ind& I, const char* fx) { bars(I.H, fx); mock::current = &I.H; mock::declared.clear(); I.x = CreateExtension(); I.x->setup(); }
static void run(Ind& I) { mock::current = &I.H; I.H.drawn.clear(); I.x->calc(0); I.x->draw(); }
static std::vector<mock::Prim> lines(const mock::Host& H) { std::vector<mock::Prim> o; for (const auto& p : H.drawn) if (p.k == 'L') o.push_back(p); return o; }
static bool baseOnly(const mock::Host& H, COLOR c) { int n = 0; for (const auto& p : lines(H)) { if (p.col != c && p.col != swd::C_GREEN && p.col != swd::C_RED) return false; if (p.col == c) ++n; } return n > 50; }
static void kill(Ind& I) { mock::current = &I.H; I.x->destroy(); delete I.x; I.x = nullptr; ok(I.H.userData == nullptr, "destroy released the chart state"); }

int main(int argc, char** argv) {
    const char* fx = argc > 1 ? argv[1] : "es_1201.csv";
    char tmpl[] = "/tmp/mfi_host_XXXXXX"; const std::string home = mkdtemp(tmpl); setenv("USERPROFILE", home.c_str(), 1);
    const std::string dir = home + "/InvestorRT/rtx/lsFlexLevels/MFI";
    mkdir((home + "/InvestorRT").c_str(), 0700); mkdir((home + "/InvestorRT/rtx").c_str(), 0700); mkdir((home + "/InvestorRT/rtx/lsFlexLevels").c_str(), 0700); mkdir(dir.c_str(), 0700);

    // 1. the rows, in template order, parameter version 2
    Ind A; make(A, fx);
    ok(mock::declared.size() == 3, "three rows");
    ok(mock::declared.size() == 3 && mock::declared[0].name == "Smoothing period" && mock::declared[0].type == 2 && mock::declared[0].i == 2, "row 1 = Smoothing period (int, default 2)");
    ok(mock::declared.size() == 3 && mock::declared[1].name == "Line colour", "row 2 = Line colour");
    ok(mock::declared.size() == 3 && mock::declared[2].name == "Smoothing type", "row 3 = Smoothing type");
    ok(A.H.paramVersion == 2, "parameter version 2");
    ok(std::string(swd::PARM_TEMPLATE) == "IUS", "template IUS");

    // 2. the default set (aligned): blue line, simple 2, the default files
    run(A);
    std::string st = slurp(dir + "/status-ES-180.txt");
    ok(has(st, "VERSION,MFI 1.10.0"), "status version 1.10.0");
    ok(has(st, "PARMS,native,ok,size 12"), "default set read natively (12 bytes): " + st.substr(0, 0));
    ok(has(st, "SETTINGS,simple 2,line 3D8BFF"), "settings line = simple 2, blue");
    ok(baseOnly(A.H, swd::C_BLUE), "default copy draws its line blue (plus green / red divergences)");
    const std::vector<mock::Prim> LA = lines(A.H);

    // 3. a second MFI on the same chart: exponential 5, orange - its own colour, its own line, its own files; the first copy unchanged
    Ind B; B.H.stored = {5, 0x00FFA500, 1}; make(B, fx); run(B);
    ok(baseOnly(B.H, 0x00FFA500), "second copy draws orange");
    const std::vector<mock::Prim> LB = lines(B.H);
    int diff = 0; for (size_t i = 0; i < std::min(LA.size(), LB.size()); ++i) if (LA[i].y1 != LB[i].y1) ++diff;
    ok(diff > 20, "exponential 5 draws a different line than simple 2 (" + std::to_string(diff) + " points differ)");
    std::string stB = slurp(dir + "/status-ES-180-e5-cFFA500.txt");
    ok(has(stB, "PARMS,native,ok") && has(stB, "SETTINGS,exponential 5,line FFA500"), "second copy's own status file (-e5-cFFA500)");
    // 3b. same smoothing, different colour: two status files, each with its own colour
    Ind D2; D2.H.stored = {2, 0x00FF0000, 0}; make(D2, fx); run(D2);
    ok(has(slurp(dir + "/status-ES-180-cFF0000.txt"), "SETTINGS,simple 2,line FF0000") && baseOnly(D2.H, 0x00FF0000), "same smoothing, red: its own file and colour");
    run(A); ok(has(slurp(dir + "/status-ES-180.txt"), "SETTINGS,simple 2,line 3D8BFF"), "the blue copy's file still says blue");
    run(A); ok(baseOnly(A.H, swd::C_BLUE), "first copy still blue after the second drew");
    ok(slurp(dir + "/status-ES-180.txt").find("exponential") == std::string::npos, "the copies write different status files (the default copy's file never shows the second copy)");
    ok(stB.size() > 0 && slurp(dir + "/status-ES-180-cFFA500.txt").empty(), "second copy's file is keyed by smoothing + colour (-e5-cFFA500)");

    // 4. IRT packs the set and wants exactly 10 bytes: the retry reads it
    Ind C; C.H.layout = 1; C.H.needExact = true; C.H.stored = {3, 0x00C0C0C0, 0}; make(C, fx); run(C);
    ok(has(slurp(dir + "/status-ES-180-s3-cC0C0C0.txt"), "PARMS,native,ok,size 10"), "packed set read with the 10-byte retry");
    ok(baseOnly(C.H, 0x00C0C0C0), "packed copy draws its own colour");

    // 5. blank / refused / out of range = the defaults, with the reason (raw bytes when IRT handed a set)
    Ind E; E.H.parmsMode = 2; make(E, fx); run(E);
    std::string stE = slurp(dir + "/status-ES-180.txt");
    ok(has(stE, "PARMS,defaults,smoothing period out of range (0),size 12,raw 000000000000000000000000"), "blank set = defaults + raw bytes");
    ok(baseOnly(E.H, swd::C_BLUE), "blank set draws the default blue");
    Ind F; F.H.parmsMode = 1; make(F, fx); run(F);
    ok(has(slurp(dir + "/status-ES-180.txt"), "PARMS,defaults,refused"), "refused set = defaults");
    Ind G; G.H.stored = {2, 0x3D8BFF, 7}; make(G, fx); run(G);
    ok(has(slurp(dir + "/status-ES-180.txt"), "smoothing type out of range (7)"), "list index out of range = defaults");
    Ind G2; G2.H.stored = {51, 0x3D8BFF, 0}; make(G2, fx); run(G2);
    ok(has(slurp(dir + "/status-ES-180.txt"), "smoothing period out of range (51)"), "period 51 = defaults");

    // 6. parmsInit: version 1 (no rows) -> the defaults saved; version 2 untouched; never reads inside
    Ind P; make(P, fx); mock::current = &P.H; P.H.inParmsInit = true;
    ok(P.x->parmsInit(1) == RTX_OK && P.H.saves == 1 && P.H.savedTmpl == "IUS", "parmsInit(1) saves");
    ok(P.H.savedVals == std::vector<long long>({2, 0x3D8BFF, 0}), "parmsInit(1) saves simple 2, blue");
    ok(P.x->parmsInit(2) == RTX_OK && P.H.saves == 1, "parmsInit(2) saves nothing");
    ok(P.H.parmsReadInInit == 0, "no getParameters inside parmsInit");
    Ind P2; P2.H.layout = 1; P2.H.needExact = true; make(P2, fx); mock::current = &P2.H;
    ok(P2.x->parmsInit(1) == RTX_OK && P2.H.saves == 1 && P2.H.savedVals == std::vector<long long>({2, 0x3D8BFF, 0}), "parmsInit retries 10 bytes when 12 is refused");
    P.H.inParmsInit = false;

    // 7. the settings window copy: a valid set is left to IRT (no fill); no valid set -> the defaults filled; OK / change never save
    Ind W; W.H.dialog = true; W.H.stored = {4, 0x00FF00FF, 1}; make(W, fx); mock::current = &W.H;
    W.x->parmsLoad(); ok(W.H.fills == 0, "window with a valid set: IRT's own values shown (no fill)");
    W.x->parmsUpdt(0); W.x->parmsApply(); ok(W.H.saves == 0, "OK / change: the plugin saves nothing (IRT keeps it with the indicator)");
    Ind W2; W2.H.dialog = true; W2.H.parmsMode = 2; make(W2, fx); mock::current = &W2.H;
    W2.x->parmsLoad(); ok(W2.H.fills == 3, "window holding no valid set: filled with the defaults (3 controls)");

    // 8. the smoothing changed on a running chart RIGHT AFTER a calc (no wait): the next calc / draw follows it, a new run with its own record,
    //    and the file it left is marked SUPERSEDED
    run(A); A.H.stored = {2, 0x3D8BFF, 2};
    run(A);
    std::string stN = slurp(dir + "/status-ES-180-n.txt");
    ok(has(stN, "SETTINGS,none 1"), "changed to None: its own status file");
    int d2 = 0; const std::vector<mock::Prim> LN = lines(A.H); for (size_t i = 0; i < std::min(LA.size(), LN.size()); ++i) if (LA[i].y1 != LN[i].y1) ++d2;
    ok(d2 > 20, "None draws the raw MFI (" + std::to_string(d2) + " points differ)");
    ok(has(slurp(dir + "/status-ES-180.txt"), "SUPERSEDED,this copy now writes status-ES-180-n.txt"), "the file left behind is marked SUPERSEDED");
    A.H.stored = {2, 0x00112233, 0}; run(A);
    ok(baseOnly(A.H, 0x00112233), "colour change right after a calc: shows at once");
    // 8b. a colour change seen by draw alone (no calc in between)
    A.H.stored = {2, 0x00445566, 0}; mock::current = &A.H; A.H.drawn.clear(); A.x->draw();
    ok(baseOnly(A.H, 0x00445566), "colour change seen by a draw with no calc");
    // 8c. a refused read between good reads keeps the copy's set (no reset to the defaults)
    Ind K; K.H.stored = {5, 0x00FFA500, 1}; make(K, fx); run(K); const std::vector<mock::Prim> LK = lines(K.H);
    K.H.parmsMode = 1; run(K);
    ok(baseOnly(K.H, 0x00FFA500) && lines(K.H).size() == LK.size(), "refused read: still exponential 5, orange");
    ok(has(slurp(dir + "/status-ES-180-e5-cFFA500.txt"), "PARMS,kept the last good set,refused"), "status says the last good set was kept");
    K.H.parmsMode = 2; run(K); ok(baseOnly(K.H, 0x00FFA500), "blank read: still orange");
    K.H.parmsMode = 0; run(K); int same = 0; const std::vector<mock::Prim> LK2 = lines(K.H); for (size_t i = 0; i < std::min(LK.size(), LK2.size()); ++i) if (LK[i].y1 == LK2[i].y1) ++same;
    ok(same == (int)LK.size(), "good read again: the same line, no reset");

    // 9. destroy everything
    for (Ind* I : {&A, &B, &D2, &C, &E, &F, &G, &G2, &P, &P2, &W, &W2, &K}) kill(*I);
    std::printf("t_mfi_host: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
