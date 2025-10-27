#ifndef FENWICK_TREE_H
#define FENWICK_TREE_H

#include "utils.h"

typedef struct FenwickTree {
    int *tree;
    int size;
} FenwickTree;

static inline FenwickTree* createFenwickTree(int size) {
    FenwickTree *fenwickTree = (FenwickTree*) malloc(sizeof(FenwickTree));
    fenwickTree -> tree = (int*) calloc(size + 1, sizeof(int));
    fenwickTree -> size = size;
    return fenwickTree;
}

static inline void updateFenwickTree(FenwickTree *fenwickTree, int index, int value) {
    while (index <= fenwickTree -> size) {
        fenwickTree -> tree[index] += value;
        index += index & (-index);
    }
}

static inline int queryFenwickTree(FenwickTree *fenwickTree, int index) {
    int sum = 0;
    while (index > 0) {
        sum += fenwickTree -> tree[index];
        index -= index & (-index);
    }
    return sum;
}

static inline void freeFenwickTree(FenwickTree *fenwickTree) {
    if (fenwickTree) {
        free(fenwickTree -> tree);
        free(fenwickTree);
    }
}

// Reset all values in the Fenwick tree to zero (keeps allocated buffer)
static inline void resetFenwickTree(FenwickTree *fenwickTree) {
    if (!fenwickTree) return;
    // tree[0] is unused; set whole buffer to zero
    for (int i = 0; i <= fenwickTree->size; ++i) fenwickTree->tree[i] = 0;
}

#endif