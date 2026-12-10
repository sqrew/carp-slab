#ifndef CARP_SLAB_BITS_H
#define CARP_SLAB_BITS_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>

static inline void cslab_zero_u32(uint32_t* base, int word_offset, int word_count) {
    if (word_count > 0) {
        memset(base + word_offset, 0, (size_t)word_count * sizeof(uint32_t));
    }
}

static inline void cslab_fill_u32(uint32_t* base, int word_offset, int word_count, uint32_t val) {
    uint32_t* p = base + word_offset;
    for (int i = 0; i < word_count; i++) {
        p[i] = val;
    }
}

static inline void cslab_copy_u32(uint32_t* dst, int dst_off, const uint32_t* src, int src_off, int word_count) {
    if (word_count > 0) {
        memmove(dst + dst_off, src + src_off, (size_t)word_count * sizeof(uint32_t));
    }
}

static inline uint32_t cslab_int_to_u32(int v) {
    return (uint32_t)v;
}

static inline int cslab_u32_to_int(uint32_t v) {
    return (int)v;
}

static inline int cslab_next_pow2(int n) {
    int p = 1;
    while (p < n && p < (1 << 30)) {
        p <<= 1;
    }
    return p;
}

static inline uint32_t cslab_quantize_q12(double val) {
    if (val <= 0.0) return 0u;
    double scaled = val * 4096.0 + 0.5;
    if (scaled >= 4294967295.0) return 4294967295u;
    return (uint32_t)scaled;
}

static inline double cslab_reconstruct_split52(uint32_t lo_q12, uint32_t hi_int) {
    return (double)hi_int + (double)lo_q12 * (1.0 / 4096.0);
}

#endif /* CARP_SLAB_BITS_H */
