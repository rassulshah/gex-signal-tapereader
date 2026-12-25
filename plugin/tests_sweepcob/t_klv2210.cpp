// t_klv2210.cpp - Price Wave 2.21.0 (Rassul 2026-12-24 20:16 CT "yes" to fixing the 4-hour key levels): a higher time frame chart's session levels = the 3-minute chart's, to the tick,
// in every session; the swept / broken level a wave names was really traded through after it was made; the post and the file are strict.
// g++ -std=c++17 -w -O2 -I.. t_klv2210.cpp -o x && ./x <folder with ES.txt NQ.txt ...: 3-minute "t o h l c v", t = bar END, local seconds>
#include "../SweepCobLogic.h"
#include "../KeyLvPost.h"
#include <cstdio>
#include <string>
#include <vector>
static int np = 0, nf = 0; static void chk(bool c, const std::string& m) { if (c) ++np; else { ++nf; std::printf("FAIL %s\n", m.c_str()); } }
typedef std::vector<swc::Bar> Bars;
static Bars load(const std::string& p) { Bars B; std::FILE* f = std::fopen(p.c_str(), "r"); if (!f) return B; swc::Bar b; while (std::fscanf(f, "%lld %lf %lf %lf %lf %lf", &b.t, &b.o, &b.h, &b.l, &b.c, &b.v) == 6) B.push_back(b); std::fclose(f); return B; }
static Bars up(const Bars& B, int per) { Bars H; long long k0 = -1; for (const swc::Bar& b : B) { const long long st = aln::sess(b.t) * 86400 - 7 * 3600, k = st + ((b.t - 1 - st) / per + 1) * per; if (k != k0) { k0 = k; swc::Bar x = b; x.t = k; H.push_back(x); } else { swc::Bar& x = H.back(); x.h = std::max(x.h, b.h); x.l = std::min(x.l, b.l); x.c = b.c; x.v += b.v; } } return H; }
int main(int c, char** v) {
    if (c < 2) { std::printf("needs the bar folder\n"); return 2; }
    {   // the text
        klp::Map M, N; M[20800]["ONH"] = 7485.25; M[20800]["PDL"] = 7366.5; M[20801]["LonHI"] = 0.98765; const std::string e = klp::encode(M); chk(klp::decode(e, N) && N == M, "there and back: " + e);
        for (const char* q : { "", "KLV1", "KLV2|1:ONH=1", "KLV1|20800:ONH=", "KLV1|20800:ONH=-1", "KLV1|20800:XXX=1", "KLV1|20801:ONH=1;20800:ONH=1", "KLV1|20800:ONH=1,ONH=2", "KLV1|20800:ONH=1;", "KLV1|x:ONH=1", "KLV1|20800:ONH=nan", "KLV1|20800" }) chk(!klp::decode(q, N) && N.empty(), std::string("garbled refused: ") + q);
        chk(klp::fileParse(klp::fileText("ESH7", M), "ESH7", N) && N == M, "the file"); chk(!klp::fileParse(klp::fileText("ESH7", M), "ESM7", N), "another contract's file is not read"); chk(klp::clean("..\\E/S H7") == "ESH7", "the file name");
        klp::Map A = M; klp::Map B; B[20800]["ONH"] = 7486; chk(klp::merge(A, B) && A[20800]["ONH"] == 7486 && A[20800]["PDL"] == 7366.5, "level by level: a level the new read does not know stays"); chk(!klp::merge(A, B), "the same again changes nothing");
        klp::Map Z; for (long s = 20000; s < 20400; ++s) for (const char* k : klp::CODES) Z[s][k] = 12345.6789 + s; klp::Map Y; klp::merge(Y, Z); chk(Y.size() == klp::KEEP && Y.rbegin()->first == 20399, "the newest 160 days"); const std::string big = klp::encode(Y); chk(big.size() <= klp::MAX_TXT + 6 && klp::decode(big, N) && N.rbegin()->first == 20399, "under 30,000 characters: " + std::to_string(big.size()));
        for (const char* k : klp::CODES) chk(swc::Engine::sesLv(k), "the engine knows the same codes"); chk(!swc::Engine::sesLv("PWH") && !swc::Engine::sesLv("PFH"), "not the full session / week"); }
    const char* mk[7] = { "ES", "NQ", "CL", "GC", "HG", "EU", "NG" }; const double tk[7] = { 0.25, 0.25, 0.01, 0.1, 0.0005, 0.00005, 0.001 };
    int lv0 = 0, bad0 = 0, lv1 = 0, bad1 = 0, miss1 = 0, nm0 = 0, nb0 = 0, nm1 = 0, nb1 = 0, noL = 0;
    for (int q = 0; q < 7; ++q) { const Bars B = load(std::string(v[1]) + "/" + mk[q] + ".txt"); chk(B.size() > 20000, std::string("bars ") + mk[q]); if (B.empty()) continue;
        swc::Engine F; F.setMarket(mk[q], tk[q], 180); klp::Map T; for (const swc::Bar& b : B) { const size_t n0 = F.L.size(); const long l0 = n0 ? F.L.rbegin()->first : 0; F.addBar(b); if (F.L.size() != n0 || (n0 && F.L.rbegin()->first != l0)) klp::merge(T, klp::pick(F.L)); }   // the truth: the whole history, session by session
        klp::Map P; for (size_t a = 0; a < B.size(); a += 2000) { const size_t z = std::min(B.size(), a + 2000), s = z > 5000 ? z - 5000 : 0; swc::Engine E; E.setMarket(mk[q], tk[q], 180); for (size_t i = s; i < z; ++i) E.addBar(B[i]); klp::merge(P, klp::pick(E.L)); }   // what his chart posts: 5,000 candles at a time, starting anywhere
        for (const auto& s : P) for (const auto& kv : s.second) chk(T.count(s.first) && T[s.first].count(kv.first) && std::fabs(T[s.first][kv.first] - kv.second) < tk[q] * 0.01, std::string(mk[q]) + " posted " + kv.first + " of " + std::to_string(s.first));
        const Bars H = up(B, 14400);
        for (int z = 0; z < 2; ++z) { swc::Engine E; E.htfMode = true; if (z) E.L3 = std::make_shared<const klp::Map>(P); E.setMarket(mk[q], tk[q], 14400); std::map<long, std::map<std::string, double> > A; for (const swc::Bar& b : H) { E.addBar(b); for (const auto& s : E.L) A[s.first] = s.second; }
            for (const auto& s : A) { for (const auto& kv : s.second) if (swc::Engine::sesLv(kv.first)) { const bool ok = T.count(s.first) && T[s.first].count(kv.first) && std::fabs(T[s.first][kv.first] - kv.second) < tk[q] * 0.6; ++(z ? lv1 : lv0); if (!ok) ++(z ? bad1 : bad0); }
                if (z && T.count(s.first)) for (const auto& kv : T[s.first]) if (!s.second.count(kv.first)) ++miss1; if (z && !P.count(s.first)) ++noL; }
            // the names: the pivot candle of each pullback, checked on the 3-minute candles inside it after the level was made
            const swc::Engine V = swc::liveView(E, nullptr); for (const swc::Wave& w : V.W) { if (w.e < 0 || w.e >= (int)V.B.size()) continue; const std::string nm = V.pullSwept(w); if (nm.empty()) continue; size_t p = 0;
                while (p <= nm.size()) { size_t e = nm.find('/', p); if (e == std::string::npos) e = nm.size(); const std::string k = nm.substr(p, e - p); p = e + 1; if (!swc::Engine::sesLv(k)) continue; const long ss = V.cls[(size_t)w.e].sess; const long long t1 = V.B[(size_t)w.e].t, t0 = t1 - 14400, d0 = (long long)ss * 86400;
                    const long long from = k.compare(0, 2, "ON") == 0 ? d0 + V.openMin * 60 : k.compare(0, 3, "Lon") == 0 ? d0 + std::min(V.openMin, 450) * 60 : k.compare(0, 4, "Asia") == 0 ? d0 + 7200 : LLONG_MIN; bool ok = false;
                    if (T.count(ss) && T[ss].count(k)) { const double x = T[ss][k]; const bool lo = w.dir < 0; for (const swc::Bar& b : B) if (b.t > t0 && b.t <= t1 && b.t - 180 >= from - 179 && (lo ? b.l < x - tk[q] * 0.25 : b.h > x + tk[q] * 0.25)) { ok = true; break; } }
                    ++(z ? nm1 : nm0); if (!ok) ++(z ? nb1 : nb0); } } } }
    std::printf("levels on the 4-hour chart: its own candles %d, wrong %d | from the 3-minute chart %d, wrong %d, missing %d, days without any %d\n", lv0, bad0, lv1, bad1, miss1, noL);
    std::printf("names on the 4-hour chart's pullbacks: before %d, not traded through %d | now %d, not traded through %d\n", nm0, nb0, nm1, nb1);
    chk(bad0 > 100, "the old way was wrong (the test can see it)"); chk(lv1 > 1500 && bad1 == 0, "no wrong level left"); chk(miss1 == 0, "no level missing"); chk(nm1 > 20 && nb1 == 0, "every name was really swept");
    std::printf(nf ? "FAILED %d pass, %d fail\n" : "ALL PASS %d pass, %d fail\n", np, nf); return nf ? 1 : 0; }
