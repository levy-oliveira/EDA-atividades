// Linear-space van Emde Boas tree over 32-bit keys, storing a multiset:
// each distinct key is stored once together with its occurrence count.
#ifndef VEB_H
#define VEB_H

#include <cstdint>
#include <ostream>

#include "hash_table.h"

// A node covers a universe of 2^w values. For w > 1 it splits into
// 2^(w/2) clusters of w/2 bits; the summary tracks the non-empty clusters.
// Widths used: 32, 16, 8, 4, 2, 1.
struct Veb {
    int w;
    uint32_t min;        // stored only here, not in the clusters
    uint32_t max;        // copy of a key stored further down (or equal to min)
    uint64_t min_count;  // occurrences of min; 0 means the node is empty
    uint64_t max_count;  // occurrences of max; only used when w == 1 and min != max
    HashTable clusters;  // high bits -> non-empty cluster
    Veb* summary;        // indices of non-empty clusters; nullptr if none
};

Veb* veb_create(int w);
void veb_destroy(Veb* v);  // frees the node and everything below it

void veb_inc(Veb* root, uint32_t x);  // INC: add one occurrence
void veb_rem(Veb* root, uint32_t x);  // REM: remove one occurrence, if present

// Smallest key strictly greater than x; false if none.
bool veb_successor(const Veb* v, uint32_t x, uint32_t& result);
// Largest key strictly smaller than x; false if none.
bool veb_predecessor(const Veb* v, uint32_t x, uint32_t& result);

// IMP: writes every occurrence in ascending order, separated by ", ".
void veb_print(Veb* root, std::ostream& out);

bool veb_empty(const Veb* v);
// Pointer to the count of key x, or nullptr if x is absent.
uint64_t* veb_counter(Veb* v, uint32_t x);

#endif
