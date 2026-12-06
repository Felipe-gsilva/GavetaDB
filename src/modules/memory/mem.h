#ifndef _MEMORY
#define _MEMORY

#include "../../defines.h"
#include "../ds/GenericLinkedList.h"
#include "../ds/GenericStack.h"

#define MB 1048576
#define KB 1024

#define DEFAULT_MEMORY_SIZE MB
#define PAGE_SIZE KB

typedef struct __page {
  int id;
  void *p;
  bool free;
  bool used;
} page;

// TODO implement page table tooling, I do think its integration is uncompleted
typedef struct __page_table {
  u64 len;
  u64 free_page_num;
  GenericStack *free_stack_gs; // u64 page ids, allocated from SYSTEM_MEMORY_POOL
  page *pages;
} page_table;

typedef struct __memory {
  sem_t memory_s;
  page_table pt;
  void *pool;
  u64 size;
  bool initialized;
} memory;

typedef struct __alloc_header {
  int id;
  u64 page_num;
} alloc_header;

#define USE_GLOBAL_MEMORY_POOL NULL
// Root pool: allocate/deallocate fall through to malloc/free. A pool's own
// bookkeeping (e.g. its free page stack) lives here, since it cannot be
// allocated from the pool it is tracking.
#define SYSTEM_MEMORY_POOL ((memory *)-1)
#define init_mem(mem_size) init_memory(USE_GLOBAL_MEMORY_POOL, mem_size)
#define clear_mem() clear_memory(USE_GLOBAL_MEMORY_POOL)
#define g_alloc(bytes) allocate(USE_GLOBAL_MEMORY_POOL, bytes)
#define g_realloc(curr_region, bytes) reallocate(USE_GLOBAL_MEMORY_POOL, curr_region, bytes)
#define g_dealloc(mem) deallocate(USE_GLOBAL_MEMORY_POOL, mem)

// mem_pool == NULL initializes the global pool, otherwise *mem_pool receives
// the new pool
void init_memory(memory **mem_pool, u64 mem_size);
void clear_memory(memory *mem_pool);

void *allocate(memory *mem_pool, u64 bytes);
void *reallocate(memory *mem_pool, void *curr_region, u64 bytes);
void deallocate(memory *mem_pool, void *mem);

alloc_header *get_header(void *ptr);

void print_page_table_status(memory *mem_pool);
bool is_mem_free(memory *mem_pool, void *ptr);
float retrieve_free_mem_percentage(memory *mem_pool);
float retrieve_used_mem_percentage(memory *mem_pool);
int second_chance(memory *mem_pool);

#endif
