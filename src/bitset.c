#include "../include/bitset.h" 

// Create a new BitSet of given number of bits
BitSet *bitset_create(size_t size) {
    BitSet *bs = (BitSet *)malloc(sizeof(BitSet));
    if (!bs) return NULL;
    bs->size = size;
    bs->bits = (unsigned char *)calloc((size + 7) / 8, sizeof(unsigned char));
    if (!bs->bits) {
        free(bs);
        return NULL;
    }
    return bs;
}

// Free the BitSet
void bitset_free(BitSet *bs) {
    if (!bs) return;
    free(bs->bits);
    free(bs);
}

// Set a bit (mark as 1)
void bitset_set(BitSet *bs, size_t i) {
    if (i >= bs->size) return;
    bs->bits[i / 8] |= (1 << (i % 8));
}

// Clear a bit (mark as 0)
void bitset_clear(BitSet *bs, size_t i) {
    if (i >= bs->size) return;
    bs->bits[i / 8] &= ~(1 << (i % 8));
}

// Toggle a bit
void bitset_toggle(BitSet *bs, size_t i) {
    if (i >= bs->size) return;
    bs->bits[i / 8] ^= (1 << (i % 8));
}

// Check if a bit is set
int bitset_check(BitSet *bs, size_t i) {
    if (i >= bs->size) return 0;
    return (bs->bits[i / 8] & (1 << (i % 8))) != 0;
}

// Count number of set bits
size_t bitset_count(BitSet *bs) {
    size_t count = 0;
    for (size_t i = 0; i < bs->size; i++) {
        if (bitset_check(bs, i)) count++;
    }
    return count;
}

// Print BitSet for debugging
void bitset_print(BitSet *bs) {
    for (size_t i = 0; i < bs->size; i++) {
        printf("%d", bitset_check(bs, i));
    }
    printf("\n");
}