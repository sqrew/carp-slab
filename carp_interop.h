#ifndef CARP_INTEROP_H
#define CARP_INTEROP_H

/* ============================================================================
 * carp-slab / carp_interop.h
 * Shared Zero-Dependency C99 Interop, NaN-Safe IEEE-754 Binary16 (`pack2x16float`
 * / `unpack2x16float`), & 32-Bit PCG Hash Primitives Across All Carp Libraries.
 * ============================================================================ */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Exact IEEE-754 binary32 -> binary16 RNE encoder matching WGSL `pack2x16float`:
 *   - Scrubs NaN -> `+0.0` (`0x0000u`)
 *   - Clamps `+-Inf` and finite overflow (`exp >= 31`) -> `+-65504.0` (`sign | 0x7BFFu`)
 *     so GPU `unpack2x16float` buffers never ingest `Inf` or `NaN`! */
static inline uint16_t cinterop_f32_to_f16(float val) {
    uint32_t fb;
    memcpy(&fb, &val, sizeof(uint32_t));
    uint32_t sign = (fb >> 16u) & 0x8000u;
    uint32_t absb = fb & 0x7FFFFFFFu;
    if (absb > 0x7F800000u) return 0u;
    if (absb == 0x7F800000u) return (uint16_t)(sign | 0x7BFFu);
    int32_t  exp  = (int32_t)((fb >> 23u) & 0xFFu) - 127 + 15;
    uint32_t mant = fb & 0x007FFFFFu;
    if (exp <= 0) {
        if (exp < -10) return (uint16_t)sign;
        mant = (mant | 0x00800000u) >> (uint32_t)(1 - exp);
        uint32_t rne = 0x00000FFFu + ((mant >> 13u) & 1u);
        return (uint16_t)(sign | ((mant + rne) >> 13u));
    } else if (exp >= 31) {
        return (uint16_t)(sign | 0x7BFFu);
    }
    uint32_t rne = 0x00000FFFu + ((mant >> 13u) & 1u);
    uint32_t rounded = mant + rne;
    if (rounded & 0x00800000u) {
        rounded = 0u;
        exp++;
        if (exp >= 31) return (uint16_t)(sign | 0x7BFFu);
    }
    return (uint16_t)(sign | ((uint32_t)exp << 10u) | (rounded >> 13u));
}

/* Exact IEEE-754 binary16 -> binary32 decoder matching WGSL `unpack2x16float` */
static inline float cinterop_f16_to_f32(uint16_t h) {
    uint32_t sign = ((uint32_t)(h & 0x8000u)) << 16u;
    uint32_t exp  = (h >> 10u) & 0x1Fu;
    uint32_t mant = h & 0x03FFu;
    uint32_t fb;
    if (exp == 0u) {
        if (mant == 0u) {
            fb = sign;
        } else {
            exp = 1u;
            while ((mant & 0x0400u) == 0u) { mant <<= 1u; exp--; }
            mant &= 0x03FFu;
            fb = sign | ((exp + (127u - 15u)) << 23u) | (mant << 13u);
        }
    } else if (exp == 31u) {
        fb = sign; /* Scrub f16 Inf/NaN words to +-0.0f on GPU readback */
    } else {
        fb = sign | ((exp + (127u - 15u)) << 23u) | (mant << 13u);
    }
    float out;
    memcpy(&out, &fb, sizeof(float));
    return out;
}

static inline uint32_t cinterop_pack2x16(float lo, float hi) {
    return (uint32_t)cinterop_f32_to_f16(lo) | ((uint32_t)cinterop_f32_to_f16(hi) << 16u);
}

static inline void cinterop_unpack2x16(uint32_t w, float* out_lo, float* out_hi) {
    *out_lo = cinterop_f16_to_f32((uint16_t)(w & 0xFFFFu));
    *out_hi = cinterop_f16_to_f32((uint16_t)(w >> 16u));
}

/* Bit-identical 32-bit PCG-RXS-M-XS hash & stateful PRNG matching WGSL `cblas_pcg_*` */
static inline uint32_t cinterop_pcg_hash_u32(uint32_t v) {
    uint32_t st = v * 747796405u + 2891336453u;
    uint32_t wd = ((st >> ((st >> 28u) + 4u)) ^ st) * 277803737u;
    return (wd >> 22u) ^ wd;
}

static inline uint32_t cinterop_pcg_next_u32(uint32_t* st) {
    uint32_t old = *st;
    *st = old * 747796405u + 2891336453u;
    uint32_t wd = ((old >> ((old >> 28u) + 4u)) ^ old) * 277803737u;
    return (wd >> 22u) ^ wd;
}

static inline float cinterop_pcg_rand01(uint32_t* st) {
    return ((float)cinterop_pcg_next_u32(st) + 0.5f) * (1.0f / 4294967296.0f);
}

#endif /* CARP_INTEROP_H */
