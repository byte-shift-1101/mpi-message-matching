#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    unsigned char *bits;  // pointer to dynamically allocated array of bytes
    size_t size;          // number of bits
} BitSet;

BitSet *bitset_create(size_t size);
void bitset_free(BitSet *bs);
void bitset_set(BitSet *bs, size_t i);
void bitset_clear(BitSet *bs, size_t i);
void bitset_toggle(BitSet *bs, size_t i);
int bitset_check(BitSet *bs, size_t i);
size_t bitset_count(BitSet *bs);
void bitset_print(BitSet *bs);