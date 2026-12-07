#include "hash_table.h"

#include <random>

static const int MIN_CAPACITY = 4;

// Four tables of 256 random values, shared by all hash tables.
static uint32_t tabulation[4][256];
static bool tabulation_ready = false;

static void fill_tabulation() {
    std::mt19937 gen(12345);  // fixed seed: reproducible runs
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 256; j++)
            tabulation[i][j] = gen();
    tabulation_ready = true;
}

static uint32_t hash_function(uint32_t key) {
    if (!tabulation_ready) fill_tabulation();
    return tabulation[0][key & 255] ^
           tabulation[1][(key >> 8) & 255] ^
           tabulation[2][(key >> 16) & 255] ^
           tabulation[3][(key >> 24) & 255];
}

// Slot holding the key, or the free slot where it belongs.
// Precondition: the table has at least one free slot.
static int find_slot(const HashTable& t, uint32_t key) {
    int mask = t.capacity - 1;
    int i = (int)(hash_function(key) & (uint32_t)mask);
    while (t.slots[i].value != nullptr && t.slots[i].key != key)
        i = (i + 1) & mask;
    return i;
}

static void resize(HashTable& t, int new_capacity) {
    Entry* old = t.slots;
    int old_capacity = t.capacity;

    t.slots = new Entry[new_capacity]();
    t.capacity = new_capacity;

    for (int i = 0; i < old_capacity; i++) {
        if (old[i].value != nullptr)
            t.slots[find_slot(t, old[i].key)] = old[i];
    }
    delete[] old;
}

void hash_init(HashTable& t) {
    t.slots = nullptr;
    t.capacity = 0;
    t.size = 0;
}

void hash_free(HashTable& t) {
    delete[] t.slots;
    hash_init(t);
}

Veb* hash_find(const HashTable& t, uint32_t key) {
    if (t.capacity == 0) return nullptr;
    return t.slots[find_slot(t, key)].value;
}

void hash_insert(HashTable& t, uint32_t key, Veb* value) {
    if (t.capacity == 0) {
        t.slots = new Entry[MIN_CAPACITY]();
        t.capacity = MIN_CAPACITY;
    }
    if ((t.size + 1) * 2 > t.capacity)
        resize(t, t.capacity * 2);

    int p = find_slot(t, key);
    t.slots[p].key = key;
    t.slots[p].value = value;
    t.size++;
}

void hash_remove(HashTable& t, uint32_t key) {
    int mask = t.capacity - 1;
    int i = find_slot(t, key);

    // Linear-probing deletion without tombstones: after freeing slot i, shift
    // back later entries of the same cluster so lookups don't stop at the hole.
    int j = i;
    while (true) {
        j = (j + 1) & mask;
        if (t.slots[j].value == nullptr) break;

        int ideal = (int)(hash_function(t.slots[j].key) & (uint32_t)mask);
        // The entry at j can move to i unless its ideal slot lies cyclically in (i, j].
        bool ideal_in_range = (i <= j) ? (i < ideal && ideal <= j)
                                       : (i < ideal || ideal <= j);
        if (!ideal_in_range) {
            t.slots[i] = t.slots[j];
            i = j;
        }
    }
    t.slots[i].value = nullptr;
    t.size--;

    if (t.size == 0) {
        hash_free(t);
    } else if (t.capacity > MIN_CAPACITY && t.size * 8 < t.capacity) {
        resize(t, t.capacity / 2);
    }
}
