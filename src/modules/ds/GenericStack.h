#ifndef __GENERIC_STACK_H
#define __GENERIC_STACK_H

#include "../../defines.h"
#include "./ds_utils.h"

// forward declaration to avoid a mem.h <-> GenericStack.h include cycle
struct __memory;

typedef struct __GenericStack {
  struct __memory *pool; // pool every node/data buffer is allocated from
  void *data;
  u32 data_size;
  struct __GenericStack *next;
  struct __GenericStack *tail;
} GenericStack;

bool init_st(GenericStack **st, u32 data_size, struct __memory *pool);
bool push_st(GenericStack **st, void *data);
bool pop_st(GenericStack **st, void *save_to);

GenericStack *top_st(GenericStack **st);
bool is_st_empty(GenericStack **st);
bool clear_st(GenericStack **st);
bool search_st(GenericStack **st, void *data, bool (*cmp_fn)(void*, void*), GenericStack **found_node);

// external
bool export_st_to_disk(GenericStack **ll, char* path, write_fallback_fn fn);
bool read_st_from_disk(GenericStack **ll, char* path, read_fallback_fn fn);
void print_generic_stack(GenericStack **st, print_callback_fn printer);

#define print_st(st, T) print_generic_stack(st, _Generic((T){0}, \
    int:    print_int_node,    \
    float:  print_float_node,  \
    char*:  print_string_node, \
    u32: print_u32_node, \
    btree_node: print_st_btree_node, \
    void*: (T){0}, \
    default: print_int_node))

#define export_st(st,  path, T) export_st_to_disk(st, path, \
    _Generic((T){0}, \
      int:    write_int_node,    \
      u32:    write_u32_node,    \
      float:  write_float_node,  \
      char*:  write_string_node, \
      void*: (T){0}, \
      default: write_int_node ))

#define read_st(st, path, T) read_st_from_disk(st, path, \
    _Generic((T){0}, \
      int:    read_int_node,    \
      u32:    read_uint32_node,    \
      float:  read_float_node,  \
      char*:  read_string_node, \
      void*: (T){0}, \
      default: read_int_node ))

#endif
