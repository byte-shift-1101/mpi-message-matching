#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    unsigned char *bits;
    size_t size;       
} BitSet;

BitSet *bitsetCreate(size_t size);
void bitsetFree(BitSet *bs);
void bitsetSet(BitSet *bs, size_t i);
void bitsetClear(BitSet *bs, size_t i);
void bitsetToggle(BitSet *bs, size_t i);
int bitsetCheck(BitSet *bs, size_t i);
size_t bitsetCount(BitSet *bs);
void bitsetPrint(BitSet *bs);