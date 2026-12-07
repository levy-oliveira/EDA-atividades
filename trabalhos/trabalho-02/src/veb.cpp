#include "veb.h"

#include <utility>

// A w-bit key is [ w/2 high bits | w/2 low bits ]:
// high = cluster index, low = position inside the cluster.

static uint32_t high_part(const Veb* v, uint32_t x) { return x >> (v->w / 2); }

static uint32_t low_part(const Veb* v, uint32_t x) {
    return x & ((1u << (v->w / 2)) - 1);
}

static uint32_t join(const Veb* v, uint32_t high, uint32_t low) {
    return (high << (v->w / 2)) | low;
}

Veb* veb_create(int w) {
    Veb* v = new Veb;
    v->w = w;
    v->min = 0;
    v->max = 0;
    v->min_count = 0;
    v->max_count = 0;
    hash_init(v->clusters);
    v->summary = nullptr;
    return v;
}

void veb_destroy(Veb* v) {
    if (v == nullptr) return;
    for (int i = 0; i < v->clusters.capacity; i++)
        veb_destroy(v->clusters.slots[i].value);
    hash_free(v->clusters);
    veb_destroy(v->summary);
    delete v;
}

bool veb_empty(const Veb* v) { return v->min_count == 0; }

// Every key is the min of some node on its path (or the max of a 1-bit node).
uint64_t* veb_counter(Veb* v, uint32_t x) {
    while (v != nullptr && !veb_empty(v)) {
        if (x == v->min) return &v->min_count;
        if (v->w == 1) return (x == v->max) ? &v->max_count : nullptr;
        if (x < v->min || x > v->max) return nullptr;

        Veb* cluster = hash_find(v->clusters, high_part(v, x));
        x = low_part(v, x);
        v = cluster;
    }
    return nullptr;
}

// Precondition: x is not in v. c is its occurrence count.
static void insert_key(Veb* v, uint32_t x, uint64_t c) {
    if (veb_empty(v)) {
        v->min = v->max = x;
        v->min_count = c;
        return;
    }

    if (v->w == 1) {
        if (x < v->min) {
            v->max = v->min;
            v->max_count = v->min_count;
            v->min = x;
            v->min_count = c;
        } else {
            v->max = x;
            v->max_count = c;
        }
        return;
    }

    // The min is not stored in the clusters: if x is smaller, it becomes the
    // new min and the old min goes down into the clusters.
    if (x < v->min) {
        std::swap(x, v->min);
        std::swap(c, v->min_count);
    }
    if (x > v->max) v->max = x;

    uint32_t high = high_part(v, x);
    uint32_t low = low_part(v, x);
    Veb* cluster = hash_find(v->clusters, high);

    if (cluster == nullptr) {
        // Empty cluster: create it holding x (O(1)), then update the summary.
        cluster = veb_create(v->w / 2);
        cluster->min = cluster->max = low;
        cluster->min_count = c;
        hash_insert(v->clusters, high, cluster);
        if (v->summary == nullptr) v->summary = veb_create(v->w / 2);
        insert_key(v->summary, high, 1);
    } else {
        insert_key(cluster, low, c);
    }
}

void veb_inc(Veb* root, uint32_t x) {
    uint64_t* counter = veb_counter(root, x);
    if (counter != nullptr)
        (*counter)++;
    else
        insert_key(root, x, 1);
}

// Precondition: x is in v. Removes the key with all its occurrences.
static void remove_key(Veb* v, uint32_t x) {
    if (v->min == v->max) {
        v->min_count = 0;
        return;
    }

    if (v->w == 1) {
        if (x == v->min) {
            v->min = v->max;
            v->min_count = v->max_count;
        } else {
            v->max = v->min;
        }
        return;
    }

    if (x == v->min) {
        // The new min is the smallest key in the clusters; it must then be
        // removed from there, since the min is not stored in the clusters.
        uint32_t first = v->summary->min;
        Veb* cluster = hash_find(v->clusters, first);
        x = join(v, first, cluster->min);
        v->min = x;
        v->min_count = cluster->min_count;
    }

    uint32_t high = high_part(v, x);
    uint32_t low = low_part(v, x);
    Veb* cluster = hash_find(v->clusters, high);
    remove_key(cluster, low);

    if (veb_empty(cluster)) {
        hash_remove(v->clusters, high);
        veb_destroy(cluster);
        remove_key(v->summary, high);
        if (veb_empty(v->summary)) {
            veb_destroy(v->summary);
            v->summary = nullptr;
        }

        if (x == v->max) {
            if (v->summary == nullptr) {
                v->max = v->min;
            } else {
                uint32_t last = v->summary->max;
                v->max = join(v, last, hash_find(v->clusters, last)->max);
            }
        }
    } else if (x == v->max) {
        v->max = join(v, high, cluster->max);
    }
}

void veb_rem(Veb* root, uint32_t x) {
    uint64_t* counter = veb_counter(root, x);
    if (counter == nullptr) return;
    if (*counter > 1)
        (*counter)--;
    else
        remove_key(root, x);
}

bool veb_successor(const Veb* v, uint32_t x, uint32_t& result) {
    if (veb_empty(v)) return false;
    if (x < v->min) { result = v->min; return true; }
    if (x >= v->max) return false;
    // Here: min <= x < max
    if (v->w == 1) { result = v->max; return true; }

    uint32_t high = high_part(v, x);
    uint32_t low = low_part(v, x);
    const Veb* cluster = hash_find(v->clusters, high);

    if (cluster != nullptr && low < cluster->max) {
        uint32_t r;
        veb_successor(cluster, low, r);
        result = join(v, high, r);
    } else {
        // The successor is the min of the next non-empty cluster.
        uint32_t next;
        veb_successor(v->summary, high, next);
        result = join(v, next, hash_find(v->clusters, next)->min);
    }
    return true;
}

bool veb_predecessor(const Veb* v, uint32_t x, uint32_t& result) {
    if (veb_empty(v)) return false;
    if (x <= v->min) return false;
    if (x > v->max) { result = v->max; return true; }
    // Here: min < x <= max
    if (v->w == 1) { result = v->min; return true; }

    uint32_t high = high_part(v, x);
    uint32_t low = low_part(v, x);
    const Veb* cluster = hash_find(v->clusters, high);

    if (cluster != nullptr && low > cluster->min) {
        uint32_t r;
        veb_predecessor(cluster, low, r);
        result = join(v, high, r);
        return true;
    }

    // With no earlier cluster, the predecessor is the min itself.
    uint32_t prev;
    if (v->summary != nullptr && veb_predecessor(v->summary, high, prev))
        result = join(v, prev, hash_find(v->clusters, prev)->max);
    else
        result = v->min;
    return true;
}

void veb_print(Veb* root, std::ostream& out) {
    if (!veb_empty(root)) {
        uint32_t x = root->min;
        bool first = true;
        while (true) {
            uint64_t times = *veb_counter(root, x);
            for (uint64_t i = 0; i < times; i++) {
                if (!first) out << ", ";
                out << x;
                first = false;
            }
            if (!veb_successor(root, x, x)) break;
        }
    }
    out << '\n';
}
