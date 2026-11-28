#ifndef PARITY_H
#define PARITY_H

#include <stdint.h>

#define WORD_BITS 32
#define MAX_PARITY_BITS 12
#define NUM_SCHEMES 8

typedef struct {
    const char *col_label;
    const char *name;
    int num_parity_bits;
    int num_check_bits;
    int overall_parity;
    uint32_t masks[MAX_PARITY_BITS];
} ParityScheme;

void parity_init_schemes(ParityScheme schemes[NUM_SCHEMES]);
uint32_t parity_encode(const ParityScheme *scheme, uint32_t data);
int parity_detects_error(const ParityScheme *scheme, uint32_t data, uint32_t error_mask);

#endif
