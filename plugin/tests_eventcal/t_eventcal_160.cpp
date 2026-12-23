// t_eventcal_160.cpp - lsEventCal 1.6.0 (host, mock SDK): the calendar right of the RS box, short words when there is less room, never on the RS box, never on
// the Options Profile's column (Rassul 2026-12-23 08:36 CT). From tests_eventcal:
//   g++ -std=c++17 -g -fsanitize=address,undefined -w -DLSPERF_FAKE -I../tests_liqprofile/mock -I.. t_eventcal_160.cpp -o x && ./x
#include "irtsdk.h"
namespace mock { Feed feed; Host* current = nullptr; }
#include "../EventCal.cpp"
#include <sys/stat.h>
static int np = 0, nf = 0;
static void chk(bool c, const std::string& m) { std::printf("%s %s\n", c ? "PASS" : "FAIL", m.c_str()); c ? ++np : ++nf; }
static std::string dump(const ecal::Layout& L) { std::string s; int y = -1; for (const ecal::Cell& c : L.cells) { if (c.y != y) { if (y >= 0) s += " / "; y = c.y; } else s += "|"; s += c.text; } return s; }
static bool clean(const ecal::Layout& L, const ecal::TextW& W) {   // inside the box, no two texts of a row on each other, every text fits its cell
    for (size_t i = 0; i < L.cells.size(); ++i) { const ecal::Cell& a = L.cells[i]; if (a.x < ecal::PAD || a.x + a.w > L.w - ecal::PAD + 1 || a.y < 0 || a.y + a.h > L.h || W(a.text, a.bold) > a.w) return false;
        for (size_t j = i + 1; j < L.cells.size(); ++j) { const ecal::Cell& b = L.cells[j]; if (b.y == a.y && b.x < a.x + a.w && a.x < b.x + b.w) return false; } } return true; }
int main() {
    using namespace ecal; const TextW W = [](const std::string& s, bool b) { int w = 0; for (char c : s) w += c == ' ' || c == ':' || c == '.' || c == 'i' || c == 'l' ? 3 : c == 'M' || c == 'W' || c == '%' ? 10 : c == '1' ? 6 : 7; return w + (b ? (int)s.size() / 4 : 0); };
    const long long now = minAbs(2026, 12, 23, 8, 36); ecal::Times T; T.ok = true; T.win = { { 510, 570 }, { 870, 900 } }; T.atr = { 40, 18 };
    const ContractLine C = contractLine("ES", "ESH7", now); const ExpiryLine X = expiryLine("ES", now); const BestLine B = bestLine(T, now);
    const Layout F = layout(std::vector<Row>(), W, C, X, B), S = compact(std::vector<Row>(), W, C, X, B, 164);
    chk(S.w > 0 && S.w <= 164 && S.w < F.w && S.h == F.h && clean(S, W), "his ES chart, 164 px: " + std::to_string(S.w) + " px (full " + std::to_string(F.w) + "): " + dump(S));
    chk(dump(S).find("ESH7|ESM7 Thu 3/11|78d") == 0 && dump(S).find("0DTE|3:00 PM|6h 24m") != std::string::npos && dump(S).find("8:30-9:30 AM|40%|now") != std::string::npos && dump(S).find("2:30-3:00 PM|18%") != std::string::npos, "the same facts in shorter words");
    { std::vector<Row> R(2); R[0].when = "Wed 9:30 AM"; R[0].name = "EIA Crude"; R[0].count = "54m"; R[0].tier = 'H'; R[0].state = ST_SOON; R[1].when = "Wed 1:00 PM"; R[1].name = "Natural Gas Storage Report (early)"; R[1].count = "4h 24m";
      const Layout Q = compact(R, W, C, X, B, 164); chk(Q.w <= 164 && clean(Q, W) && Q.rules.size() == 1 && dump(Q).find("9:30 AM|EIA Crude|54m") != std::string::npos && dump(Q).find("..|4h 24m") != std::string::npos, "events: " + dump(Q));
      int bad = 0, none = 0; for (int w = 60; w <= 400; w += 3) { const Layout q = compact(R, W, C, X, B, w); if (!q.w) ++none; else if (q.w > w || !clean(q, W)) ++bad; } chk(bad == 0 && none > 5, "every room 60 - 400 px: fits, or nothing (" + std::to_string(none) + " too narrow)"); }
    for (const char* sy : { "ESZ6", "ESM7", "ESH7" }) for (int d = 1; d <= 28; d += 3) { const long long n2 = minAbs(2027, 3, d, 9, 0); const Layout q = compact(std::vector<Row>(), W, contractLine("ES", sy, n2), expiryLine("ES", n2), bestLine(T, n2), 170); if (!(q.w > 0 && clean(q, W))) chk(false, std::string("roll days ") + sy + " " + std::to_string(d) + " " + dump(q)); }
    // the place
    auto bx = [](int l, int t, int r, int b) { Box4 q; q.on = true; q.l = l; q.t = t; q.r = r; q.b = b; return q; }; const Box4 P = bx(3, 65, 1215, 462), no;
    { const Place p = place(P, bx(850, 65, 1125, 132), bx(3, 65, 194, 462), 229, 60, 150, 60); chk(p.ok && !p.shortW && p.l == 850 && p.t == 65, "room for the full words: right of the RS box"); }
    { const Place p = place(P, bx(689, 65, 851, 132), bx(3, 65, 194, 462), 229, 60, 150, 60); chk(p.ok && p.shortW && p.l == 689 && p.t == 65, "his ES chart: the short words, right of the RS box"); }
    { const Place p = place(P, bx(760, 65, 851, 132), bx(3, 65, 194, 462), 229, 60, 150, 60); chk(p.ok && p.t == 133 && p.l >= 195 && p.l + (p.shortW ? 150 : 229) == 851, "no room beside it: under it at the price area's edge"); }
    { const Place p = place(P, no, bx(3, 65, 194, 462), 229, 60, 150, 60); chk(p.ok && p.l == 195 && p.t == 65, "no RS box: right of the Options Profile"); }
    { const Place p = place(P, no, no, 229, 60, 150, 60); chk(p.ok && p.l == 3 && p.t == 65, "neither: the corner as before"); }
    chk(!place(bx(0, 0, 500, 30), no, no, 229, 60, 150, 60).ok, "a pane too low: nothing");
    // the host
    char tmpl[] = "/tmp/ecalXXXXXX"; const std::string up = mkdtemp(tmpl); setenv("USERPROFILE", up.c_str(), 1); setenv("TZ", "America/Chicago", 1); tzset();
    const std::string flex = up + "/InvestorRT/rtx/lsFlexLevels"; mkdir((up + "/InvestorRT").c_str(), 0700); mkdir((up + "/InvestorRT/rtx").c_str(), 0700); mkdir(flex.c_str(), 0700);
    { std::ofstream f((flex + "/LRA-ActiveTimes-ES.csv").c_str()); f << "VERSION,1\nMARKET,ES\nWIN,510,570\nWIN,870,900\nWATR,510,570,40\nWATR,870,900,18\n"; }
    mock::Host es; es.root = "ES"; es.symbol = "ESH7"; es.seconds = 180; es.chart = "es3m"; es.bars.resize(120); for (int i = 0; i < 120; ++i) es.bars[(size_t)i].time = 1000 + i; es.paneLeft = 3; es.paneTop = 65; es.paneRight = 1215; es.paneBottom = 462; mock::current = &es;
    EventCal* x = static_cast<EventCal*>(CreateExtension()); x->calc(0); const std::string kF = bb::key("LRA_ECF_", "ESH7", 180, "es3m"), kO = bb::key("LRA_OPC_", "ESH7", 180, "es3m"), kE = bb::key("LRA_ECR_", "ESH7", 180, "es3m");
    auto post = [&](const std::string& k, int l, int t, int r, int b, long long age) { bb::Rect q; q.l = l; q.t = t; q.r = r; q.b = b; bb::bbSet(k, bb::encBanner(ecMs() - age, q)); };
    auto got = [&](bb::Rect& r) { es.draws.clear(); x->draw(); std::string v; r = bb::Rect(); return bb::bbGet(kE, v) && !v.empty() && bb::decBanner(v, -1, r); }; bb::Rect r;
    bb::bbSet(kF, std::string()); bb::bbSet(kO, std::string()); bool ok = got(r); chk(ok && r.l == 3 && r.t == 65, "host: alone in the corner"); const int fw = r.r - r.l;
    post(kO, 3, 65, 194, 462, 0); post(kF, 689, 65, 851, 132, 20LL * 60000); ok = got(r); chk(ok && r.l == 689 && r.r <= 851 && r.t == 65, "host: right of the RS box, also after a quiet 20 minutes (" + std::to_string(r.l) + " - " + std::to_string(r.r) + ")");
    int out = 0; for (const auto& d : es.draws) if (d.x < 689 || (d.r > 0 && d.r > 852)) ++out; chk(out == 0 && !es.draws.empty(), "host: nothing drawn outside its room");
    post(kF, 750, 65, 1125, 132, 0); ok = got(r); chk(ok && r.l == 750 && r.r - r.l == fw, "host: enough room = the full words");
    // (review) the RS box ends at the price area's edge (a 1 px room is posted): under the box, never on it; a narrow price area: the short words under it
    post(kO, 3, 65, 194, 462, 0); post(kF, 851, 65, 852, 132, 0); ok = got(r); chk(ok && r.t == 133 && r.r <= 853 && r.l >= 195, "host: no room beside the RS box: under it (" + std::to_string(r.l) + " - " + std::to_string(r.r) + ")");
    post(kF, 380, 65, 390, 132, 0); ok = got(r); chk(ok && r.t == 133 && r.l >= 195 && r.r <= 391, "host: a narrow price area: the short words under the RS box (" + std::to_string(r.l) + " - " + std::to_string(r.r) + ")");
    post(kF, 260, 65, 270, 132, 0); ok = got(r); chk(!ok, "host: too narrow for both: nothing, and its board entry is gone");
    post(kF, 1300, 65, 1500, 132, 0); ok = got(r); chk(ok && r.l == 195, "host: a room of another pane size is not used"); bb::bbSet(kF, std::string());
    {   auto rss = []() { long a = 0, b = 0; std::FILE* f = std::fopen("/proc/self/statm", "r"); if (f) { if (std::fscanf(f, "%ld %ld", &a, &b) != 2) b = 0; std::fclose(f); } return b * 4; };   // 6,000 draws in changing rooms: the memory stays flat
        long m0 = 0; for (int i = 0; i < 6000; ++i) { if (i == 2000) m0 = rss(); const int w = 120 + (i * 37) % 300; post(kF, 689, 65, 689 + w, 132, 0); es.draws.clear(); x->draw(); } const long m1 = rss();
        if (std::getenv("SOAK")) std::printf("memory %ld -> %ld kB over 4,000 draws\n", m0, m1); chk(m1 - m0 < 1500 || !std::getenv("SOAK"), "memory flat over 4,000 draws"); }
    x->destroy(); delete x; std::printf("t_eventcal_160: %d pass, %d fail\n", np, nf); return nf ? 1 : 0;
}
