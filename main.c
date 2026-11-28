#include "parity.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* splitmix64 prng */
static inline uint64_t rng_next(uint64_t *state) {
    uint64_t z = (*state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* pick k random bits in 32-bit mask */
static uint32_t sample_error_mask(uint64_t *rng, int k) {
    if (k <= 0) return 0U;
    if (k >= WORD_BITS) return 0xFFFFFFFFU;

    uint8_t pos[WORD_BITS];
    for (int i = 0; i < WORD_BITS; i++) {
        pos[i] = (uint8_t)i;
    }

    uint32_t mask = 0U;
    for (int i = 0; i < k; i++) {
        int j = i + (int)(rng_next(rng) % (uint64_t)(WORD_BITS - i));
        uint8_t tmp = pos[i];
        pos[i] = pos[j];
        pos[j] = tmp;
        mask |= 1U << pos[i];
    }
    return mask;
}

int main(int argc, char **argv) {
    uint64_t trials = 1000000ULL;
    int k_max = 32;

    if (argc > 1) trials = strtoull(argv[1], NULL, 10);
    if (argc > 2) k_max = atoi(argv[2]);
    if (trials == 0 || k_max < 1 || k_max > WORD_BITS || argc > 3) {
        fprintf(stderr, "usage: %s [trials_per_k] [k_max (1..32)]\n", argv[0]);
        return 1;
    }

    ParityScheme schemes[NUM_SCHEMES];
    parity_init_schemes(schemes);

    uint64_t rng = 0x5A17C0DECAFEBEEFULL;
    uint64_t total_det[NUM_SCHEMES] = {0};

    printf("parity coverage (%%) | 32-bit data | %" PRIu64 " trials/k\n\n", trials);

    printf(" %2s", "k");
    for (int s = 0; s < NUM_SCHEMES; s++) {
        printf(" | %7s", schemes[s].col_label);
    }
    printf("\n----+---------+---------+---------+---------+---------+---------+---------+---------\n");

    for (int k = 1; k <= k_max; k++) {
        uint64_t det[NUM_SCHEMES] = {0};
        for (uint64_t t = 0; t < trials; t++) {
            uint32_t data = (uint32_t)(rng_next(&rng) >> 32);
            uint32_t err = sample_error_mask(&rng, k);
            for (int s = 0; s < NUM_SCHEMES; s++) {
                if (parity_detects_error(&schemes[s], data, err)) {
                    det[s]++;
                }
            }
        }

        printf(" %2d", k);
        for (int s = 0; s < NUM_SCHEMES; s++) {
            total_det[s] += det[s];
            printf(" | %7.3f", ((double)det[s] / (double)trials) * 100.0);
        }
        printf("\n");
    }

    printf("\nsummary (k = 1..%d):\n", k_max);
    printf("%-30s | %4s | %7s | %8s\n", "scheme", "bits", "overhd", "mean");
    printf("-------------------------------+------+---------+---------\n");
    for (int s = 0; s < NUM_SCHEMES; s++) {
        double mean = ((double)total_det[s] / ((double)trials * (double)k_max)) * 100.0;
        double overhd = ((double)schemes[s].num_parity_bits / WORD_BITS) * 100.0;
        printf("%-30s | %4d | %6.2f%% | %7.3f%%\n",
               schemes[s].name, schemes[s].num_parity_bits, overhd, mean);
    }
    return 0;
}
