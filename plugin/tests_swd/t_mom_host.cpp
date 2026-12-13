// t_mom_host.cpp (2026-12-13) - lsMOM is untouched by the MFI settings (SweepDivHost 1.1.0 without SWD_SETTINGS): no rows, parameter version 1,
// a blue line, the default files, no PARMS line, getParameters never called.
#include "mock_mfi/irtsdk.h"
namespace mock { Host* current = nullptr; }
#include "../Momentum.cpp"
#include <fstream>
#include <sstream>
#include <sys/stat.h>
static int fails = 0, checks = 0;
static void ok(bool c, const char* m) { ++checks; if (!c) { ++fails; std::printf("FAIL %s\n", m); } }
int main(int argc, char** argv) {
    char tmpl[] = "/tmp/mom_host_XXXXXX"; const std::string home = mkdtemp(tmpl); setenv("USERPROFILE", home.c_str(), 1);
    const std::string dir = home + "/InvestorRT/rtx/lsFlexLevels/MOM";
    mkdir((home + "/InvestorRT").c_str(), 0700); mkdir((home + "/InvestorRT/rtx").c_str(), 0700); mkdir((home + "/InvestorRT/rtx/lsFlexLevels").c_str(), 0700); mkdir(dir.c_str(), 0700);
    mock::Host H; { std::ifstream f(argc > 1 ? argv[1] : "es_1201.csv"); std::string l; while (std::getline(f, l)) { std::stringstream s(l); long long t; double o, h, lo, c, v; char k;
        if (!(s >> t >> k >> o >> k >> h >> k >> lo >> k >> c >> k >> v)) continue; H.t.push_back((RTDATE)t); H.f[0].push_back((float)o); H.f[1].push_back((float)h); H.f[2].push_back((float)lo); H.f[3].push_back((float)c); H.vol.push_back((unsigned long)v); } }
    H.first = (int)H.t.size() - 150; H.stored = {9, 0x00FFA500, 1};
    mock::current = &H; mock::declared.clear(); cppExtension* x = CreateExtension(); x->setup();
    ok(mock::declared.empty(), "no rows"); ok(H.paramVersion == 1, "parameter version 1");
    x->calc(0); x->draw();
    int blue = 0, other = 0; for (const auto& p : H.drawn) if (p.k == 'L') { if (p.col == swd::C_BLUE) ++blue; else if (p.col != swd::C_GREEN && p.col != swd::C_RED) ++other; }
    ok(blue > 50 && other == 0, "blue line only");
    ok(H.reads == 0, "getParameters never called");
    std::ifstream sf(dir + "/status-ES-180.txt"); std::stringstream ss; ss << sf.rdbuf(); const std::string st = ss.str();
    ok(st.find("VERSION,MOM") != std::string::npos && st.find("PARMS,") == std::string::npos, "default status file, no PARMS line");
    x->destroy(); delete x; ok(H.userData == nullptr, "destroyed");
    std::printf("t_mom_host: %d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
