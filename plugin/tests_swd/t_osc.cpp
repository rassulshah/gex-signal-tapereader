// t_osc.cpp (2026-12-13, SweepDiv 1.8.0) - the MFI smoothing of the settings, checked against an independent computation on the real ES 12-01
// candles: Simple N (incl. the default 2 = the 1.7.0 line), Exponential N (alpha 2 / (N + 1), seeded with the simple average of the first N),
// None (= the raw MFI); Momentum ignores the settings; the file tags; the set decode (range checks, blank set); layout's base colour.
// Build: g++ -std=c++17 -O1 -fsanitize=address,undefined -Werror -Wall -Wextra -Wno-misleading-indentation -I<plugin> t_osc.cpp -o to && ./to es_1201.csv
#include "../SweepDiv.h"
#include <fstream>
#include <sstream>
using namespace swd;
static int fails = 0, checks = 0;
static void ok(bool c, const std::string& m) { ++checks; if (!c) { ++fails; std::printf("FAIL %s\n", m.c_str()); } }
static std::vector<Bar> load(const char* p) { std::vector<Bar> B; std::ifstream f(p); std::string l; while (std::getline(f, l)) { Bar b; char c; std::stringstream s(l); if (s >> b.t >> c >> b.o >> c >> b.h >> c >> b.l >> c >> b.c >> c >> b.v) B.push_back(b); } return B; }
static std::vector<double> rawMfi(const std::vector<Bar>& B) {   // written out again, independently
    std::vector<double> r(B.size(), NAN);
    for (size_t i = 5; i < B.size(); ++i) { double up = 0, dn = 0; for (size_t j = i - 4; j <= i; ++j) { double tp = (B[j].h + B[j].l + B[j].c) / 3, tq = (B[j-1].h + B[j-1].l + B[j-1].c) / 3; if (tp > tq) up += tp * B[j].v; else if (tp < tq) dn += tp * B[j].v; } r[i] = dn <= 0 ? 100 : 100 - 100 / (1 + up / dn); }
    return r;
}
// SweepDiv 1.7.0's osc() for the MFI, verbatim (MFI_N 5, MFI_SM 2) - the default must reproduce it bit for bit
static std::vector<double> old17(const std::vector<Bar>& B) {
    const size_t n = B.size(); std::vector<double> out(n, NAN); std::vector<double> raw(n, NAN);
    for (size_t i = MFI_N; i < n; ++i) { double pos = 0, neg = 0;
        for (size_t j = i - MFI_N + 1; j <= i; ++j) { const double tp = (B[j].h + B[j].l + B[j].c) / 3.0, tp0 = (B[j - 1].h + B[j - 1].l + B[j - 1].c) / 3.0, f = tp * std::max(0.0, B[j].v); if (tp > tp0) pos += f; else if (tp < tp0) neg += f; }
        raw[i] = neg <= 0 ? 100.0 : 100.0 - 100.0 / (1.0 + pos / neg); }
    for (size_t i = 0; i < n; ++i) { if (i + 1 < (size_t)MFI_SM) continue; double s = 0; bool ok = true; for (size_t j = i + 1 - MFI_SM; j <= i; ++j) { if (!fin(raw[j])) { ok = false; break; } s += raw[j]; } if (ok) out[i] = s / MFI_SM; }
    return out;
}
static bool same(double a, double b) { return (std::isnan(a) && std::isnan(b)) || std::fabs(a - b) < 1e-9; }
int main(int argc, char** argv) {
    const std::vector<Bar> B = load(argc > 1 ? argv[1] : "es_1201.csv"); ok(B.size() > 400, "fixture");
    const std::vector<double> R = rawMfi(B);
    for (int N : {1, 2, 3, 5, 14}) {
        OscCfg c; c.type = SM_SIMPLE; c.n = N; const std::vector<double> I = osc(B, MFI, c); int bad = 0;
        for (size_t i = 0; i < B.size(); ++i) { double e = NAN; if (i + 1 >= (size_t)N) { double s = 0; bool g = true; for (size_t j = i + 1 - N; j <= i; ++j) { if (std::isnan(R[j])) g = false; s += R[j]; } if (g) e = s / N; } if (!same(e, I[i])) ++bad; }
        ok(bad == 0, "simple " + std::to_string(N) + " (" + std::to_string(bad) + " differ)");
    }
    { const std::vector<double> a = old17(B), b = osc(B, MFI, OscCfg()); int bad = 0; for (size_t i = 0; i < B.size(); ++i) if (!(a[i] == b[i] || (std::isnan(a[i]) && std::isnan(b[i])))) ++bad; ok(bad == 0, "the default = SweepDiv 1.7.0's osc, bit for bit"); }
    {   // EMA with a gap inside the seed window restarts the seed (no NaN poisoning)
        std::vector<Bar> S(B.begin(), B.begin() + 60); S[8].v = 0; S[8].h = S[8].l = S[8].c = NAN;   // a broken candle -> NaN readings around it
        OscCfg c; c.type = SM_EXP; c.n = 5; const std::vector<double> I = osc(S, MFI, c); int fin = 0; for (size_t i = 30; i < I.size(); ++i) if (!std::isnan(I[i])) ++fin;
        ok(fin == 30, "EMA recovers after a gap (" + std::to_string(fin) + " / 30 defined)"); }
    for (int N : {2, 5, 9}) {
        OscCfg c; c.type = SM_EXP; c.n = N; const std::vector<double> I = osc(B, MFI, c); int bad = 0; size_t i0 = 5;
        double e = 0; for (size_t j = i0; j < i0 + N; ++j) e += R[j]; e /= N; const double a = 2.0 / (N + 1);
        for (size_t i = 0; i < B.size(); ++i) { double x = NAN; if (i == i0 + N - 1) x = e; else if (i > i0 + N - 1) { e = a * R[i] + (1 - a) * e; x = e; } if (!same(x, I[i])) ++bad; }
        ok(bad == 0, "exponential " + std::to_string(N) + " (" + std::to_string(bad) + " differ)");
    }
    { OscCfg c; c.type = SM_NONE; c.n = 7; const std::vector<double> I = osc(B, MFI, c); int bad = 0; for (size_t i = 0; i < B.size(); ++i) if (!same(R[i], I[i])) ++bad; ok(bad == 0, "none = the raw MFI"); }
    { OscCfg c; c.type = SM_EXP; c.n = 9; const std::vector<double> a = osc(B, MOM), b = osc(B, MOM, c); int bad = 0; for (size_t i = 0; i < B.size(); ++i) if (!same(a[i], b[i])) ++bad; ok(bad == 0, "momentum ignores the settings"); }
    { OscCfg c; c.n = 0; const std::vector<double> I = osc(B, MFI, c); ok(I.size() == B.size(), "period 0 clamps (no crash)"); c.n = 999; const std::vector<double> J = osc(B, MFI, c); ok(J.size() == B.size(), "period 999 clamps"); }
    { std::vector<Bar> S(B.begin(), B.begin() + 8); OscCfg c; c.type = SM_EXP; c.n = 9; const std::vector<double> I = osc(S, MFI, c); bool allNan = true; for (double x : I) if (!std::isnan(x)) allNan = false; ok(allNan, "too few candles for the EMA seed = nothing"); }
    // tags
    OscCfg d; ok(cfgTag(d) == "", "default tag empty"); d.col = 0xFF0000; ok(cfgTag(d) == "", "colour not in the tag");
    OscCfg e; e.type = SM_EXP; e.n = 5; ok(cfgTag(e) == "-e5", "-e5"); OscCfg s3; s3.n = 3; ok(cfgTag(s3) == "-s3", "-s3"); OscCfg nn; nn.type = SM_NONE; nn.n = 9; ok(cfgTag(nn) == "-n", "-n");
    ok(parmDefaults() == "2,4033535,0", "defaults string " + parmDefaults());
    // decode
    unsigned char r[16] = {0}; OscCfg o; std::string why;
    ok(!parseParms(r, 16, o, why) && why.find("period") != std::string::npos, "blank set refused");
    int n = 5; unsigned col = 0x00ABCDEF; short t = 1; std::memcpy(r, &n, 4); std::memcpy(r + 4, &col, 4); std::memcpy(r + 8, &t, 2);
    ok(parseParms(r, 16, o, why) && o.n == 5 && o.col == 0xABCDEF && o.type == SM_EXP, "decode 5 / ABCDEF / exponential");
    ok(!parseParms(r, 9, o, why), "short buffer refused");
    t = 3; std::memcpy(r + 8, &t, 2); ok(!parseParms(r, 16, o, why), "type 3 refused");
    t = 0; std::memcpy(r + 8, &t, 2); col = 0x01ABCDEF; std::memcpy(r + 4, &col, 4); ok(parseParms(r, 16, o, why) && o.col == 0xABCDEF, "colour top byte ignored, the set kept");
    // layout base colour
    View v; v.l = 0; v.t = 0; v.r = 500; v.b = 200; v.first = 0; v.last = (int)B.size() - 1; v.X = [](int i) { return (double)i; };
    const std::vector<double> I = osc(B, MFI); std::vector<int> col0(B.size(), 0); col0[100] = 1;
    const std::vector<Seg> P1 = layout(I, col0, MFI, v), P2 = layout(I, col0, MFI, v, 0x00FFA500);
    bool b1 = true, b2 = true; for (const Seg& s : P1) if (s.col != C_BLUE && s.col != C_GREEN) b1 = false; for (const Seg& s : P2) if (s.col != 0x00FFA500 && s.col != C_GREEN) b2 = false;
    ok(b1 && b2 && P1.size() == P2.size(), "layout: base colour for the plain line, green / red kept");
    std::printf("t_osc: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
