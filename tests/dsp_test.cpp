#include "../Source/Dsp.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <new>

static int allocs = 0;
void* operator new(std::size_t n) { ++allocs; if (void* p = std::malloc(n)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

int main() {
    nion::Engine e; e.prepare(48000);
    nion::Params p;
    for (auto& v : p.v) v = { -60, 0, 10, 0, 0, 0, 0, 1 };
    p.direct = false; p.hpfHz = 0;
    p.v[0].gainDb = 0;
    static float l[4800], r[4800];
    const int before = allocs;

    l[0] = r[0] = 1; e.process(l, r, l, r, 4800, p);          // delay exacto
    int peak = 0; for (int i = 0; i < 4800; ++i) if (std::fabs(l[i]) > std::fabs(l[peak])) peak = i;
    std::printf("eco en la muestra %d (esperado 480)\n", peak);
    assert(peak == 480);

    for (auto& v : p.v) v = { 6, 0.3f, 100, 100, 1, 12, 100, 40 };   // caso extremo
    p.direct = true; p.hpfHz = 200; p.lowDb = 12; p.highDb = 12;
    float maxv = 0;
    for (int b = 0; b < 200; ++b) {
        for (int i = 0; i < 4800; ++i) l[i] = r[i] = (float) std::rand() / RAND_MAX * 2 - 1;
        e.process(l, r, l, r, 4800, p);
        for (float x : l) { assert(! nion::isBad(x)); maxv = std::max(maxv, std::fabs(x)); }
    }
    std::printf("pico en caso extremo: %.1f (estable)\n", maxv);
    assert(maxv < 200);

    p.bypass = true;                                          // bypass transparente
    for (int k = 0; k < 10; ++k) e.process(l, r, l, r, 4800, p);
    for (float& x : l) x = 0.25f;
    e.process(l, r, l, r, 4800, p);
    assert(l[100] == 0.25f);
    assert(allocs == before);
    std::puts("OK: sin asignaciones en process()");
}
