// lsRevRead 0.49.0 todLoad on REAL session files (lsFlexLevels\RevRead\ES-ESZ6-180-<session>.csv): the book's time-of-day normal
// usage: t_tod <dir> <stem> <current session yyyymmdd>
#include "../OrderFlowFeed.h"
#include "../HitBack.h"
#include <cassert>
#include <iostream>
int main(int argc, char** argv) {
  if (argc < 4) return 2;
  const std::string d = argv[1], stemS = argv[2], cur = argv[3];
  std::map<long long, long long> todB; int files = 0; size_t rows = 0, bad = 0;
  const std::vector<std::string> back = off::daysBefore(cur, hbk::TOD_DAYS_BACK); assert((int)back.size() == hbk::TOD_DAYS_BACK);
  for (size_t i = 0; i < back.size() && files < hbk::TOD_SESSIONS; ++i) {
    off::SessionFile hf; hf.open(back[i], d + "/" + stemS + "-" + back[i] + ".csv", std::string(), std::string(), (size_t)off::REC_NUMS);
    if (!hf.load() || hf.rows.empty()) continue;
    ++files;
    for (std::map<long long, off::Row>::const_iterator it = hf.rows.begin(); it != hf.rows.end(); ++it) { ++rows;
      off::Rec rr; if (!off::recFrom(it->second.nums, 0, rr) || rr.partial) { ++bad; continue; }
      todB[it->first] = (rr.addC[off::BID] - rr.pullC[off::BID]) - (rr.addC[off::ASK] - rr.pullC[off::ASK]); } }
  std::cout << "files " << files << ", rows " << rows << ", partial / unreadable " << bad << ", book candles " << todB.size() << "\n";
  assert(files >= 3 && todB.size() > 500);
  // the normal of the newest file's candles one "day" later (= what Monday's candles would get)
  int have = 0, none = 0; double lo = 1e18, hi = 0;
  for (std::map<long long, long long>::const_reverse_iterator it = todB.rbegin(); it != todB.rend() && have + none < 300; ++it) {
    int n = 0; const double nrm = hbk::todNormal(todB, it->first + 3 * 86400LL, 180, &n);
    if (nrm > 0) { ++have; lo = std::min(lo, nrm); hi = std::max(hi, nrm); } else ++none; }
  std::cout << "normals for the next session's same times: with " << have << ", without " << none << ", range " << lo << " .. " << hi << " lots\n";
  assert(have > 200);
  std::cout << "t_tod OK\n"; return 0;
}
