#ifndef HASH_MAP_H
#define HASH_MAP_H

#include <stdint.h>

typedef struct HashBucket
{
    char *key;
    uint32_t value;
    struct HashBucket *next;
} HashBucket_t;

typedef struct
{
    uint32_t size;
    HashBucket_t **buckets;
} HashMap_t;

HashMap_t *HashMap_Create(uint32_t size);
uint8_t HashMap_Put(HashMap_t *hash_map, const char *key, uint32_t index_col);
uint8_t HashMap_Get(HashMap_t *hash_map, const char *key, uint32_t *result);
void HashMap_Free(HashMap_t *hash_map);

#endif // HASH_MAP_H