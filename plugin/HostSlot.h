#ifndef LS_HOST_SLOT_H
#define LS_HOST_SLOT_H
// HostSlot.h (2026-10-12) -- the SDK's per-chart user-data slot, used safely.
// The audited indicators keep each chart's state in getUserData()/setUserData() so two charts on one DLL do not share it.
// If the host does NOT keep the pointer we set (getUserData() reads back something else), fail closed.  A shared fallback
// would mix two charts' subscriptions, counters and recorder files, which is worse than showing no diagnostic on that host.
#include <new>
// (Rassul 2026-12-03 18:11 CT "go for all" on the independent review) how many per-chart states this DLL created; a steady number = no state lost and rebuilt (the
// Delta Profile / Event Calendar / Reversal Read memory growth: a state created inside draw() was not kept by IRT, so every draw made a new one)
inline long long& hostSlotMade() { static long long n = 0; return n; }
template <class T> struct HostSlot {
    bool noSlot = false;
    template <class X> T* get(X* x, bool create)
    {
        if (noSlot) return nullptr;
        T* p = static_cast<T*>(x->getUserData());
        if (!p && create) {
            p = new (std::nothrow) T();
            if (!p) return nullptr;
            x->setUserData(p); ++hostSlotMade();
            if (x->getUserData() != p) {                          // host has no usable per-chart slot
                delete p; noSlot = true;
                return nullptr;
            }
        }
        return p;
    }
    template <class X> void release(X* x)
    {
        if (noSlot) return;
        T* p = static_cast<T*>(x->getUserData());
        if (p) { delete p; x->setUserData(nullptr); }
    }
};
#endif
