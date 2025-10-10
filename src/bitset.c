#include "../include/bitset.h" 

BitSet *bitsetCreate(size_t size) {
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

void bitsetFree(BitSet *bs) {
    if (!bs) return;
    free(bs->bits);
    free(bs);
}

void bitsetSet(BitSet *bs, size_t i) {
    if (i >= bs->size) return;
    bs->bits[i / 8] |= (1 << (i % 8));
}

void bitsetClear(BitSet *bs, size_t i) {
    if (i >= bs->size) return;
    bs->bits[i / 8] &= ~(1 << (i % 8));
}

void bitsetToggle(BitSet *bs, size_t i) {
    if (i >= bs->size) return;
    bs->bits[i / 8] ^= (1 << (i % 8));
}

int bitsetCheck(BitSet *bs, size_t i) {
    if (i >= bs->size) return 0;
    return (bs->bits[i / 8] & (1 << (i % 8))) != 0;
}

size_t bitsetCount(BitSet *bs) {
    size_t count = 0;
    for (size_t i = 0; i < bs->size; i++) {
        if (bitsetCheck(bs, i)) count++;
    }
    return count;
}

void bitsetPrint(BitSet *bs) {
    for (size_t i = 0; i < bs->size; i++) {
        printf("%d", bitsetCheck(bs, i));
    }
    printf("\n");
}