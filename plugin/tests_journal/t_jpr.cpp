#include "../JournalProbeLogic.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace jpr;
    Stats s = stats("Long at LonLO.\r\nStopped early.\nLesson: wait"); assert(s.crlf == 1 && s.lf == 1 && s.lines == 3 && s.words == 7);
    const std::string t = "a|b\\c\r\nd\ne";
    assert(unescape(escape(t)) == "a|b\\c\nd\ne");
    Note n; n.dt = 123456; n.price = 7251.25; n.ct = 1796830000; n.text = "Long at LonLO | stop 7240\r\nheld 5 min";
    Note m; assert(parseLine(fmt(n), m) && m.dt == n.dt && std::fabs(m.price - n.price) < 1e-9 && m.ct == n.ct && m.text == "Long at LonLO | stop 7240\nheld 5 min");
    assert(!parseLine("N|x|1|2|t", m) && !parseLine("N|1|-1|2|t", m) && !parseLine("junk", m) && !parseLine("N|1|nan|2|t", m));
    std::vector<Note> v = parse(fmt(n) + "bad\n" + fmt(n)); assert(v.size() == 2);
    std::vector<std::string> w = wrap("The quick brown fox jumps over the lazy dog", 10, 20);
    for (auto& l : w) assert(l.size() <= 10);
    assert(w.size() == 5 && w[0] == "The quick");
    w = wrap("one\n\ntwo", 10, 10); assert(w.size() == 3 && w[1].empty());
    w = wrap("aaaaaaaaaaaaaaaaaaaaaaaaa", 10, 10); assert(w.size() == 3 && w[0].size() == 10);
    w = wrap(std::string(500, 'x'), 40, 3); assert(w.size() == 3 && w[2].size() <= 40 && w[2].substr(w[2].size() - 3) == "...");
    w = wrap("", 10, 3); assert(w.size() == 1);
    std::string big(9000, 'y'); assert(escape(big).size() == MAX_TEXT);
    std::puts("t_jpr OK"); return 0;
}
