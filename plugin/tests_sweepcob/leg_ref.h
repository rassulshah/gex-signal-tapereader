// the rotation chip (2.18.0) written again from the rule alone, for the tests: H = the closed candles, f = the forming one (may be null)
#ifndef LEG_REF_H
#define LEG_REF_H
#include <algorithm>
#include <vector>
// an independent chip: the closed candles H (+ f), written from the rule alone
static int legRef(const std::vector<swc::Bar>& H, const swc::Bar* f, bool day = true) {
    std::vector<swc::Bar> A = H; if (f) A.push_back(*f); const int n = (int)A.size(), nc = (int)H.size(); if (nc < 8) return 0;
    int d = 0, x = 0, s = 0;
    for (int j = 1; j < n; ++j) { if (j == 1) { d = A[1].h >= A[0].h ? 1 : -1; x = s = 0; }
        if (d > 0) { if (A[j].h > A[x].h) x = j; else if (j >= 3 && A[j].l < std::min({ A[j - 1].l, A[j - 2].l, A[j - 3].l })) { s = x; x = j; d = -1; } }
        else { if (A[j].l < A[x].l) x = j; else if (j >= 3 && A[j].h > std::max({ A[j - 1].h, A[j - 2].h, A[j - 3].h })) { s = x; x = j; d = 1; } } }
    if (SWC_CHIP_ZZ) return d;   // (2.41.0, Rassul 2026-12-28 09:15 CT "either the zigzag is up or dn")
    int p = s, dir = d;
    for (int k = x + 1; k < n; ++k) if (k >= 2 && (d < 0 ? A[k].h > std::max(A[k - 1].h, A[k - 2].h) : A[k].l < std::min(A[k - 1].l, A[k - 2].l))) { p = x; dir = -d; break; }
    // (2.40.0) the daily: a 2-day turn that is not confirmed changes nothing while the chart's own ZigZag goes on and its leg was confirmed
    auto conf = [&](int q, int e) { if (q >= nc) return false; if (q > 0 && (e > 0 ? A[q].c > A[q].o && A[q].c > A[q - 1].h : A[q].c < A[q].o && A[q].c < A[q - 1].l)) return true; for (int k = q + 1; k < nc; ++k) if (e > 0 ? A[k].c > A[q].h : A[k].c < A[q].l) return true; return false; };
    if (day && dir != d && !conf(p, dir) && conf(s, d)) { p = s; dir = d; }
    if (p >= nc) return 0; bool ok = false;
    if (p > 0) ok = dir > 0 ? A[p].c > A[p].o && A[p].c > A[p - 1].h : A[p].c < A[p].o && A[p].c < A[p - 1].l;
    for (int k = p + 1; k < nc; ++k) if (dir > 0 ? A[k].c > A[p].h : A[k].c < A[p].l) ok = true;
    if (!ok) return 0; if (!day) return dir;
    // (2.38.0) from the confirming candle on: the newest close outside the candle before it; against the leg = "-"
    int first = -1; if (p > 0 && (dir > 0 ? A[p].c > A[p].o && A[p].c > A[p - 1].h : A[p].c < A[p].o && A[p].c < A[p - 1].l)) first = p;
    for (int k = p + 1; k < nc && first < 0; ++k) if (dir > 0 ? A[k].c > A[p].h : A[k].c < A[p].l) first = k;
    for (int k = n - 1; k >= first && k > 0; --k) { const int side = A[k].c > A[k - 1].h ? 1 : A[k].c < A[k - 1].l ? -1 : 0; if (side) return side == dir ? dir : 0; }
    return dir; }
#endif
