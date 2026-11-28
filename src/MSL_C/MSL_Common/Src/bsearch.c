// Reference: Metrowerks MSL_C bsearch.c (reconstructed from target)
#include <stdlib.h>

/*
 * bsearch
 *
 * Binary search in a sorted array of num_members elements of size member_size.
 */
// 0x802B8E98
void* bsearch(const void* key, const void* table_base, size_t num_members, size_t member_size,
              _compare_function compare_members) {
    char* mp;
    size_t l;
    size_t r;
    size_t m;
    int c;

    if (key == NULL || table_base == NULL || num_members == 0 || member_size == 0 || compare_members == NULL) {
        return NULL;
    }

    c = compare_members(key, table_base);
    if (c == 0) {
        return (void*)table_base;
    }
    if (c < 0) {
        return NULL;
    }

    l = 1;
    r = num_members - 1;

    while (l <= r) {
        m = (l + r) >> 1;
        mp = (char*)table_base + member_size * m;
        c = compare_members(key, mp);

        if (c == 0) {
            return mp;
        }
        if (c < 0) {
            r = m - 1;
        }
        if (c >= 0) {
            l = m + 1;
        }
    }

    return NULL;
}
