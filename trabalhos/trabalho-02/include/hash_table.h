// Open-addressing hash table (linear probing): 32-bit key -> Veb*.
// Capacity is a power of 2; it doubles when load exceeds 1/2 and halves
// when load drops below 1/8. Hash: simple tabulation hashing.
#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <cstdint>

struct Veb;

// value == nullptr marks a free slot.
struct Entry {
    uint32_t key;
    Veb* value;
};

struct HashTable {
    Entry* slots;  // nullptr while the table is empty
    int capacity;  // 0 or a power of 2, at least 4
    int size;
};

void hash_init(HashTable& t);

// Frees the slot array; does not destroy the Veb values.
void hash_free(HashTable& t);

// Returns nullptr if the key is absent.
Veb* hash_find(const HashTable& t, uint32_t key);

// Precondition: key is not in the table.
void hash_insert(HashTable& t, uint32_t key, Veb* value);

// Precondition: key is in the table. Does not destroy the value.
// Frees the slot array if the table becomes empty.
void hash_remove(HashTable& t, uint32_t key);

#endif
