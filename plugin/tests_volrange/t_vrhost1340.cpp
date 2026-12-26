// t_vrhost1340.cpp - lsVolRead / lsRangeRead 1.34.0 on the mock SDK: the whole plugin draws the strip (its own font size, inside the pane, over the right bars), then goes back to the pane's font.
// Build: g++ -std=c++17 -DLSPERF_FAKE [-DVR_RANGE=1] -DOFF_REAL_WIDTHS -I. -I../tests_liqprofile/mock -I.. t_vrhost1340.cpp
#include "../VolRead.cpp"
#include <cstdio>
namespace mock { Host* current = nullptr; }
static int np = 0, nf = 0; static void C(bool c, const std::string& w) { std::printf("%s %s\n", c ? "PASS" : "FAIL", w.c_str()); c ? ++np : ++nf; }
int main() { mkdir("vrh_tmp", 0755); setenv("USERPROFILE", "vrh_tmp", 1);
    for (int bw : { 22, 18, 15, 10 }) { mock::Host h; h.symbol = "ESH7"; h.root = "ES"; h.chart = "ES3"; h.seconds = 180; h.tick = 0.25f; h.barW = bw; h.paneRight = 1400; h.paneTop = 20; h.paneBottom = 150; unsigned s = 7; auto rnd = [&]() { s = s * 1103515245u + 12345u; return (s >> 16) % 1000; }; float px = 7400; std::vector<double> vo, rg; std::vector<int> up;
        for (int i = 0; i < 60; ++i) { mock::Bar b; b.time = 1766000000ul + 180ul * i; const int d = (int)(rnd() % 25) - 12, a = 1 + (int)(rnd() % 8), z = 1 + (int)(rnd() % 8); b.open = px; b.close = px + d * 0.25f; b.high = std::max(b.open, b.close) + a * 0.25f; b.low = std::min(b.open, b.close) - z * 0.25f; b.volume = 1000 + rnd() * 5; px = b.close; vo.push_back(b.volume); up.push_back(b.close >= b.open); h.bars.push_back(b); }
        mock::current = &h; cppExtension* x = CreateExtension(); x->setup(); x->init(); for (int k = 0; k < 3; ++k) { h.draws.clear(); x->calc(0); x->draw(); }
        int nums = 0, box = 0, bad = 0, small = 0; for (const mock::Draw& d : h.draws) { if (d.type == "text" && (d.fsize == 8 || d.fsize == 7)) { ++nums; if (d.y < h.paneTop || d.y > h.paneTop + 14) ++bad; if (d.text.find_first_not_of("0123456789.") != std::string::npos) ++bad; if (std::atof(d.text.c_str()) >= 1.2 - 1e-9) ++box; } else if (d.type == "text" && d.fsize != 9) ++small; }
        std::printf("  bar %d px: %d draws, %d strip numbers, %d of them 1.2+\n", bw, (int)h.draws.size(), nums, box); C(nums > (bw > 12 ? 40 : 3) && bad == 0 && small == 0 && box > 0, "bars of " + std::to_string(bw) + " px: the strip is drawn at its own size, in its place, the rest at 9"); x->destroy(); delete static_cast<VolRead*>(x); }
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
