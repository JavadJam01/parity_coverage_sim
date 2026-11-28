#include "parity.h"

/* 1 if odd set bits, else 0 */
static inline uint32_t parity32(uint32_t x) {
    x ^= x >> 16;
    x ^= x >> 8;
    x ^= x >> 4;
    return (0x6996U >> (x & 0x0FU)) & 1U;
}

void parity_init_schemes(ParityScheme schemes[NUM_SCHEMES]) {
    /* 1. parity per word: 1 bit for all 32 bits */
    schemes[0] = (ParityScheme){
        "word", "1. word", 1, 1, 0, {0xFFFFFFFFU}
    };

    /* 2. parity per byte: four 8-bit bytes */
    schemes[1] = (ParityScheme){"byte", "2. byte", 4, 4, 0, {0}};
    for (int b = 0; b < 4; b++) {
        schemes[1].masks[b] = 0xFFU << (8 * b);
    }

    /* 3. parity per chip: eight 4-bit chips */
    schemes[2] = (ParityScheme){"chip", "3. chip (8x4-bit)", 8, 8, 0, {0}};
    for (int c = 0; c < 8; c++) {
        schemes[2].masks[c] = 0x0FU << (4 * c);
    }

    /* 4. parity per multiple chips: 4 bit-slices across 8 chips */
    schemes[3] = (ParityScheme){"mchip", "4. multiple chips", 4, 4, 0, {0}};
    for (int s = 0; s < 4; s++) {
        schemes[3].masks[s] = 0x11111111U << s;
    }

    /* 5. interlaced parity: 4 groups, stride 4 */
    schemes[4] = (ParityScheme){"interl", "5. interlaced", 4, 4, 0, {0}};
    for (int g = 0; g < 4; g++) {
        schemes[4].masks[g] = 0x11111111U << g;
    }

    /* 6a. overlapped parity: hamming(38,32), check bits at powers of 2 */
    schemes[5] = (ParityScheme){"ham38", "6a. overlapped (hamming 38,32)", 6, 6, 0, {0}};
    uint8_t hpos[WORD_BITS];
    int idx = 0;
    for (int pos = 1; pos <= 38; pos++) {
        if ((pos & (pos - 1)) != 0) {
            hpos[idx++] = (uint8_t)pos;
        }
    }
    for (int m = 0; m < 6; m++) {
        uint32_t mask = 0U;
        for (int i = 0; i < WORD_BITS; i++) {
            if ((hpos[i] >> m) & 1U) {
                mask |= 1U << i;
            }
        }
        schemes[5].masks[m] = mask;
    }

    /* 6b. overlapped parity: sec-ded(39,32) = hamming + overall bit */
    schemes[6] = schemes[5];
    schemes[6].col_label = "secded";
    schemes[6].name = "6b. overlapped (sec-ded 39,32)";
    schemes[6].num_parity_bits = 7;
    schemes[6].overall_parity = 1;

    /* 7. horizontal-vertical parity: 4x8 matrix (4 rows + 8 cols) */
    schemes[7] = (ParityScheme){"hv4x8", "7. horizontal-vertical (4x8)", 12, 12, 0, {0}};
    for (int r = 0; r < 4; r++) {
        schemes[7].masks[r] = 0xFFU << (8 * r);
    }
    for (int c = 0; c < 8; c++) {
        schemes[7].masks[4 + c] = 0x01010101U << c;
    }
}

uint32_t parity_encode(const ParityScheme *scheme, uint32_t data) {
    uint32_t p = 0U;
    for (int i = 0; i < scheme->num_check_bits; i++) {
        p |= parity32(data & scheme->masks[i]) << i;
    }
    if (scheme->overall_parity) {
        p |= (parity32(data) ^ parity32(p)) << scheme->num_check_bits;
    }
    return p;
}

int parity_detects_error(const ParityScheme *scheme, uint32_t data, uint32_t error_mask) {
    return parity_encode(scheme, data) != parity_encode(scheme, data ^ error_mask);
}
