#include "hash_map.h"
#include <stdlib.h>
#include <string.h>

#define HASH_VALUE 5381u

static uint32_t hash(const char *key, uint32_t size)
{
    uint32_t hash_value = HASH_VALUE;
    int32_t ch;

    while ((ch = *(key++)))
    {
        hash_value = ((hash_value << 5) + hash_value) + ch;
    }

    return hash_value % size;
}

HashMap_t *HashMap_Create(uint32_t size)
{
    HashMap_t *hash_map = (HashMap_t *)malloc(sizeof(HashMap_t));
    if (!hash_map)
    {
        return NULL;
    }

    hash_map->size = size;
    hash_map->buckets = (HashBucket_t **)calloc(size, sizeof(HashBucket_t *));
    if (!hash_map->buckets)
    {
        free(hash_map);
        return NULL;
    }

    return hash_map;
}

uint8_t HashMap_Put(HashMap_t *hash_map, const char *key, uint32_t idx)
{
    if (!hash_map || !key)
        return 1;

    uint32_t bucket_index = hash(key, hash_map->size);

    HashBucket_t *current = hash_map->buckets[bucket_index];
    while (current)
    {
        if (strcmp(current->key, key) == 0)
        {
            current->value = idx;
            return 0;
        }
        current = current->next;
    }

    HashBucket_t *new_bucket = (HashBucket_t *)malloc(sizeof(HashBucket_t));
    if (!new_bucket)
        return 2;

    size_t key_len = strlen(key) + 1;

    new_bucket->key = (char *)malloc(key_len);
    if (!new_bucket->key)
    {
        free(new_bucket);
        return 3;
    }

    memcpy(new_bucket->key, key, key_len);

    new_bucket->value = idx;
    new_bucket->next = hash_map->buckets[bucket_index];
    hash_map->buckets[bucket_index] = new_bucket;

    return 0;
}

uint8_t HashMap_Get(HashMap_t *hash_map, const char *key, uint32_t *result)
{
    if ((!hash_map) || (!key) || (!result))
    {
        return 1;
    }

    uint32_t bucket_index = hash(key, hash_map->size);

    HashBucket_t *current = hash_map->buckets[bucket_index];
    while (current)
    {
        if (strcmp(current->key, key) == 0)
        {
            *result = current->value;
            return 0;
        }
        current = current->next;
    }

    return 1;
}

void HashMap_Free(HashMap_t *hash_map)
{
    if (!hash_map)
        return;

    for (uint32_t i = 0; i < hash_map->size; ++i)
    {
        HashBucket_t *current = hash_map->buckets[i];
        while (current)
        {
            HashBucket_t *next = current->next;
            free(current->key); // освобождаем ключ
            free(current);      // освобождаем структуру
            current = next;
        }
    }

    free(hash_map->buckets);
    free(hash_map);
}
