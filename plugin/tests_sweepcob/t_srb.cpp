// t_srb.cpp - SrBoard 1.1.0 (Rassul 2026-12-17 15:13 CT; 1.1.0 20:38 CT: 64 rects, the newest first): the SR badge rectangles on the banner board
#include "../SrBoard.h"
#include <cstdio>
#include <string>
static int passes = 0, fails = 0;
#define CHECK(c, msg) do { if (c) ++passes; else { ++fails; std::printf("FAIL %s (line %d)\n", msg, __LINE__); } } while (0)
int main() {
    CHECK(std::string(srb::VERSION) == "1.1.0" && std::string(srb::PREFIX) == "LRA_SRX_" && srb::MAX_RECTS == 64, "SrBoard 1.1.0, LRA_SRX_, 64");
    std::vector<srb::Rect> R; srb::Rect a; a.l = 100; a.t = 200; a.r = 140; a.b = 230; R.push_back(a); srb::Rect b; b.l = 300; b.t = 50; b.r = 320; b.b = 65; R.push_back(b);
    const std::string s = srb::enc(5000, R);
    CHECK(s == "5000|100,200,140,230|300,50,320,65", "encoded");
    std::vector<srb::Rect> D = srb::dec(s, 6000);
    CHECK(D.size() == 2 && D[0].l == 100 && D[0].b == 230 && D[1].r == 320 && D[1].t == 50, "decoded both");
    CHECK(srb::dec(s, 5000 + srb::FRESH_MS + 1).empty(), "stale: none");
    CHECK(srb::dec(s, 4000).empty(), "a stamp from the future: none");
    CHECK(srb::dec(s, -1).size() == 2, "any age");
    CHECK(srb::dec("", 6000).empty() && srb::dec("abc|1,2,3,4", 6000).empty() && srb::dec("5000", 6000).empty(), "empty / bad stamp / no rects");
    CHECK(srb::dec("5000|1,2,3|10,10,20,20", 6000).size() == 1, "a 3-number rect skipped, the good one kept");
    CHECK(srb::dec("5000|1,2,3,4,5|10,10,20,20", 6000).size() == 1, "a 5-number rect skipped");
    CHECK(srb::dec("5000|10,10,5,20|10,x,20,20|10,10,20,20", 6000).size() == 1, "inverted / non-number rects skipped");
    std::vector<srb::Rect> M; for (int k = 0; k < 90; ++k) { srb::Rect r; r.l = 1000 + k; r.t = 300; r.r = 1050 + k; r.b = 330; M.push_back(r); }
    CHECK(srb::dec(srb::enc(1, M), 2).size() == (size_t)srb::MAX_RECTS, "at most 64 (90 posted, full-size numbers: the 8192 cap holds)");
    srb::Rect big; big.l = 0; big.t = 0; big.r = 5000; big.b = 10; CHECK(srb::enc(1, {big}) == "1", "an oversized rect is not posted");
    {   // the host (lsSweepCobZig): white SR badges, green / red text, posted under LRA_SRX_
        std::FILE* fp = std::fopen("../SweepCob.cpp", "rb"); std::string h; if (fp) { char buf[65536]; size_t k; while ((k = std::fread(buf, 1, sizeof buf, fp)) > 0) h.append(buf, k); std::fclose(fp); }
        CHECK(h.find("r.draw(0, w, w, DRAW_OPAQUE, PAT_SOLID);") != std::string::npos && h.find("setTextColor((COLOR)(b.low ? srh::C_UP : srh::C_DN)); setFont(fb);") != std::string::npos, "white fill, green / red text");
        CHECK(h.find("bb::key(srb::PREFIX, sy2, getSecondsPerBar(), cl2)") != std::string::npos && h.find("bb::bbSet(key, R.empty() ? std::string() : srb::enc(ms2, R));") != std::string::npos, "posted on the banner board, cleared when none");
        CHECK(h.find("for (size_t q = srBox.size(); q-- > 0;) { const SrBox& b = srBox[q];") != std::string::npos, "(1.1.0) posted newest first");
        CHECK(h.find("setVersion(\"2.12.5\")") != std::string::npos, "Price Wave 2.12.0"); }
    std::printf("%s %d pass, %d fail\n", fails ? "FAILED" : "ALL PASS", passes, fails);
    return fails ? 1 : 0;
}
