#include "HashTable.h"
#include "../memory/mem.h"

static GenericLinkedList *get_bucket_list(HashTable *ht, u32 i) {
  GenericLinkedList **slot = darray_get_pointer(ht->bucket_heads, i);
  return slot ? *slot : NULL;
}

bool init_ht(HashTable **ht, u32 data_size, u16 max_key_size, hash_fn h,
             memory *pool) {
  *ht = allocate(pool, sizeof(HashTable));
  if (!*ht) {
    g_error(HASH_TABLE_ERROR, "Failed to allocate Hash Table struct");
    return false;
  }

  (*ht)->pool = pool;
  (*ht)->h = h;
  (*ht)->data_size = data_size;
  (*ht)->max_key_size = max_key_size;
  (*ht)->bucket_heads =
      darray_create(sizeof(GenericLinkedList *), INITIAL_HT_SIZE, pool);
  if (!(*ht)->bucket_heads) {
    g_error(HASH_TABLE_ERROR, "Failed to create hash table");
    return false;
  }
  for (int i = 0; i < INITIAL_HT_SIZE; i++) {
    GenericLinkedList *l = NULL;
    if (!init_ll(&l, sizeof(bucket), pool)) {
      g_error(HASH_TABLE_ERROR, "Failed to create bucket list");
      return false;
    }
    darray_push((*ht)->bucket_heads, &l);
  }

  return true;
}

bool clear_ht(HashTable **ht) {
  if (!ht || !*ht) {
    g_error(HASH_TABLE_ERROR, "Invalid Inputs");
    return false;
  }

  memory *pool = (*ht)->pool;
  for (u32 i = 0; i < darray_size((*ht)->bucket_heads); i++) {
    GenericLinkedList *bl = get_bucket_list(*ht, i);
    if (!bl) continue;

    // buckets own their key/data buffers; free them before the nodes
    bucket b;
    while (remove_ll(&bl, &b)) {
      deallocate(pool, b.key);
      deallocate(pool, b.data);
    }
    clear_ll(&bl);
  }

  darray_destroy((*ht)->bucket_heads);
  deallocate(pool, *ht);
  *ht = NULL;
  return true;
}

bool put_ht(HashTable **ht, char *key, void *data) {
  if (!ht || !*ht || !(*ht)->bucket_heads) {
    g_error(HASH_TABLE_ERROR, "Invalid Inputs");
    return false;
  }

  if (!key) {
    g_error(HASH_TABLE_ERROR, "Key to insert is NULL");
    return false;
  }

  if (!data) {
    g_error(HASH_TABLE_ERROR, "Data to insert is NULL");
    return false;
  }

  // the stored copy is truncated by snprintf below; the caller's key is never
  // written to (it may be a string literal)
  size_t key_len = strlen(key);
  if (key_len > (*ht)->max_key_size) {
    g_warn(HASH_TABLE_ERROR, "Truncating %d bytes from key",
           (int)(key_len - (*ht)->max_key_size));
  }

  // hash index
  u32 i = (*ht)->h(key) % darray_size((*ht)->bucket_heads);

  if (i >= darray_size((*ht)->bucket_heads)) {
    g_error(HASH_TABLE_ERROR, "Hash index out of bounds");
    return false;
  }

  GenericLinkedList *bl = get_bucket_list(*ht, i);

  if (!bl) {
    g_error(HASH_TABLE_ERROR, "Did not find a valid bucket to insert data!");
    return false;
  }

  // existing key: overwrite its value in place
  for (GenericLinkedList *node = bl->next; node; node = node->next) {
    bucket *existing = (bucket *)node->data;
    if (strncmp(existing->key, key, (*ht)->max_key_size) == 0) {
      memcpy(existing->data, data, (*ht)->data_size);
      g_debug(HASH_TABLE_STATUS, "Updated key: %s at index: %u\n", key, i);
      return true;
    }
  }

  // insert_ll copies the bucket struct, so it can live on the stack; the
  // key/data buffers it points to are owned by the table
  bucket b;
  b.data = allocate((*ht)->pool, (*ht)->data_size);
  b.key = allocate((*ht)->pool, (*ht)->max_key_size + 1);
  if (!b.data || !b.key) {
    if (b.data) deallocate((*ht)->pool, b.data);
    if (b.key) deallocate((*ht)->pool, b.key);
    g_error(HASH_TABLE_ERROR, "Could not allocate bucket buffers");
    return false;
  }
  memcpy(b.data, data, (*ht)->data_size);
  snprintf(b.key, (*ht)->max_key_size + 1, "%s", key);

  if (!insert_ll(&bl, &b)) {
    deallocate((*ht)->pool, b.data);
    deallocate((*ht)->pool, b.key);
    g_error(HASH_TABLE_ERROR, "Could not insert data into Hash Table bucket");
    return false;
  }

  g_debug(HASH_TABLE_STATUS, "Inserted key: %s at index: %u\n", key, i);
  return true;
}

void *lookup_ht(HashTable **ht, void *k, cmp_fn f) {
  if (!ht || !*ht)
    return NULL;

  u32 i = (*ht)->h(k) % darray_size((*ht)->bucket_heads);
  printf("Looking up key at index: %u\n", i);

  GenericLinkedList *ll = get_bucket_list(*ht, i);

  if (!ll)
    return NULL;

  bucket search_key = {.key = k};
  bucket *found_key = NULL;
  if (!search_ll(&ll, &search_key, f, (void**)&found_key)) {
    g_debug(HASH_TABLE_STATUS, "Key not found in Hash Table %s\n");
    return NULL;
  }

  if (!found_key) {
    g_error(HASH_TABLE_ERROR, "No data found for the given key");
    return NULL;
  }

  return found_key->data;
}

char **get_ht_keys(HashTable **ht, u32 *n_keys) {
  if (n_keys) *n_keys = 0;
  if (!ht || !*ht) {
    g_error(HASH_TABLE_ERROR, "Hash Table is not initialized! Stop getting its keys!");
    return NULL;
  }

  u32 n_buckets = darray_size((*ht)->bucket_heads);
  u32 total = 0;
  for (u32 i = 0; i < n_buckets; i++) {
    GenericLinkedList *gl = get_bucket_list(*ht, i);
    total += gl ? get_ll_size(&gl) : 0;
  }

  // NULL-terminated, so it can be walked without the count
  char **keys = allocate((*ht)->pool, (total + 1) * sizeof(char *));
  if (!keys) {
    g_error(HASH_TABLE_ERROR, "Could not allocate keys array");
    return NULL;
  }

  u32 k = 0;
  for (u32 i = 0; i < n_buckets; i++) {
    GenericLinkedList *gl = get_bucket_list(*ht, i);
    if (!gl) continue;

    for (GenericLinkedList *node = gl->next; node; node = node->next) {
      bucket *b = (bucket *)node->data;
      u32 len = strlen(b->key) + 1;
      keys[k] = allocate((*ht)->pool, len);
      if (!keys[k]) {
        g_error(HASH_TABLE_ERROR, "Could not allocate key copy");
        free_ht_keys(ht, keys);
        return NULL;
      }
      memcpy(keys[k], b->key, len);
      k++;
    }
  }
  keys[k] = NULL;

  if (n_keys) *n_keys = k;
  return keys;
}

void free_ht_keys(HashTable **ht, char **keys) {
  if (!ht || !*ht || !keys) return;
  for (char **k = keys; *k; k++) deallocate((*ht)->pool, *k);
  deallocate((*ht)->pool, keys);
}


// ---------- HASH FUNCTIONS ----------
u32 polynomial_rolling_hash_fn(char *key) {
  int n = strlen(key);
  int p = 31, m = 1e9 + 7;
  u32 h_value = 0;
  int p_pow = 1;
  for (int i = 0; i < n; ++i) {
    h_value = (h_value + (key[i] - 'a' + 1) * p_pow) % m;
    p_pow = (p_pow * p) % m;
  }

  return h_value;
}

u32 djb2(char *str) {
  unsigned long hash = 5381;
  int c;

  while ((c = *str++))
    hash = ((hash << 5) + hash) + c;

  return hash;
}

static inline uint32_t murmur_32_scramble(uint32_t k) {
  k *= 0xcc9e2d51;
  k = (k << 15) | (k >> 17);
  k *= 0x1b873593;
  return k;
}

u32 murmur3_32(char *key) {
  // this is a geek for geeks implementation of murmur3 hash function
  u32 h = 0x12345678;
  u32 k;
  size_t len = strlen(key);
  /* Read in groups of 4. */
  for (size_t i = len >> 2; i; i--) {
    // Here is a source of differing results across endiannesses.
    // A swap here has no effects on hash properties though.
    memcpy(&k, key, sizeof(uint32_t));
    key += sizeof(uint32_t);
    h ^= murmur_32_scramble(k);
    h = (h << 13) | (h >> 19);
    h = h * 5 + 0xe6546b64;
  }
  /* Read the rest. */
  k = 0;
  for (size_t i = len & 3; i; i--) {
    k <<= 8;
    k |= key[i - 1];
  }
  // A swap is *not* necessary here because the preceding loop already
  // places the low bytes in the low places according to whatever endianness
  // we use. Swaps only apply when the memory is copied in a chunk.
  h ^= murmur_32_scramble(k);
  /* Finalize. */
  h ^= len;
  h ^= h >> 16;
  h *= 0x85ebca6b;
  h ^= h >> 13;
  h *= 0xc2b2ae35;
  h ^= h >> 16;
  return h;
}
