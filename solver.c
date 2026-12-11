/* Cache Lab Bonus: infer cache properties from the probe API. */
#include "solver.h"

/* Return whether n distinct blocks can all stay resident. */
static int fits(uint32_t stride, int n)
{
    cache_flush();
    for (int i = 0; i < n; ++i)
        cache_load((uint32_t)i * stride);
    for (int i = 0; i < n; ++i)
        if (!cache_load((uint32_t)i * stride))
            return 0;
    return 1;
}

/* Probe one victim per fresh trial, so a miss cannot spoil a second check. */
static int find_policy(uint32_t stride, int E)
{
    if (E == 1)
        return POLICY_LRU;  /* Policy does not matter for a direct-mapped cache. */

    int maybe_lru = 1;
    int maybe_fifo = 1;
    for (int trial = 0; trial < 128 && (maybe_lru || maybe_fifo); ++trial) {
        cache_flush();
        for (int i = 0; i < E; ++i)
            cache_load((uint32_t)i * stride);
        cache_load(0);  /* LRU protects block 0; FIFO still replaces it. */
        cache_load((uint32_t)E * stride);

        int victim = trial % 2;
        int hit = cache_load((uint32_t)victim * stride);
        if (hit != (victim == 0))
            maybe_lru = 0;
        if (hit != (victim == 1))
            maybe_fifo = 0;
    }
    if (maybe_lru)
        return POLICY_LRU;
    if (maybe_fifo)
        return POLICY_FIFO;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b = 0;
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        ++b;

    /* The maximum allowed set count guarantees a same-set stride. */
    int E = 1;
    while (E < 16 && fits(1u << (b + 9), E + 1))
        ++E;

    /* Below the real s, the first E+1 blocks spread over at least two sets. */
    int s = 1;
    while (s < 9 && fits(1u << (b + s), E + 1))
        ++s;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = find_policy(1u << (b + s), E);
    report(b, s, E, policy, write_allocate);
}
