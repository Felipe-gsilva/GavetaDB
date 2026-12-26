#include "GenericStack.h"
#include "../log/log.h"
#include "../memory/mem.h"

bool is_st_empty(GenericStack **st) {
  if (*st && (*st)->next) return false;
  return true;
}

static GenericStack *create_generic_stack_entry(void *data, u32 data_size, memory *pool) {
  GenericStack *st = allocate(pool, sizeof(GenericStack));
  if (!st) return NULL;

  st->pool = pool;
  st->data_size = data_size;
  st->next = NULL;
  st->tail = NULL;
  if (data != NULL) {
    st->data = allocate(pool, data_size);
    if (!st->data) {
      deallocate(pool, st);
      return NULL;
    }
    memcpy(st->data, data, data_size);
    return st;
  }

  st->data = NULL;
  return st;
}

bool init_st(GenericStack **st, u32 data_size, memory *pool) {
  assert(data_size > 0);
  (*st) = create_generic_stack_entry(NULL, data_size, pool);
  if (!*st) {
    g_error(STACK_ERROR, "Could not allocate stack sentinel");
    return false;
  }
  (*st)->tail = *st;
  return true;
}

bool push_st(GenericStack **st, void *data) {
  if (!st || !*st) {
    g_error(STACK_ERROR, "Stack not initialized");
    return false;
  }

  GenericStack *new_node =
      create_generic_stack_entry(data, (*st)->data_size, (*st)->pool);
  if (!new_node) {
    g_error(STACK_ERROR, "Could not create new generic stack node");
    return false;
  }

  GenericStack *sentinel = *st;

  new_node->next = sentinel->next;
  sentinel->next = new_node;

  return true;
}

bool pop_st(GenericStack **st, void *save_to) {
  if (is_st_empty(st)) return false;

  GenericStack *sentinel = *st;
  GenericStack *node_to_remove = sentinel->next;

  if (save_to) {
    memcpy(save_to, node_to_remove->data, node_to_remove->data_size);
  }

  sentinel->next = node_to_remove->next;

  if (sentinel->tail == node_to_remove) {
    sentinel->tail = sentinel;
  }

  if (node_to_remove->data) deallocate(sentinel->pool, node_to_remove->data);

  deallocate(sentinel->pool, node_to_remove);

  return true;
}

GenericStack *top_st(GenericStack **st) {
  if (is_st_empty(st)) {
    g_error(STACK_EMPTY, "Trying to top a empty generic stack!");
    return NULL;
  }

  return (*st)->next;
}

void print_generic_stack(GenericStack **st, print_callback_fn printer){
  if (is_st_empty(st)) {
    printf("Stack is empty\n");
    return;
  }

  GenericStack *aux = (*st)->next;

  int i = 0;
  while (aux != NULL) {
    if (aux->data) {
      printf("Stack with data_size %d. Entry [%d]: ", (*st)->data_size, i);
      printer(aux->data);
    }
    aux = aux->next;
    i++;
  }
}

bool clear_st(GenericStack **st) {
  if (!st || !*st) {
    g_warn(STACK_STATUS, "trying to dealocate a non allocated stack!");
    return false;
  }

  GenericStack *helper = (*st);
  while (!is_st_empty(st)) pop_st(st, NULL);

  deallocate(helper->pool, helper);
  *st = NULL;
  return true;
}

bool search_st(GenericStack **st, void *data, bool (*cmp_fn)(void *, void *), GenericStack **found_node){
  if (!*st || is_st_empty(st)) {
    g_error(STACK_ERROR, "Trying to search in a empty stack");
    return false;
  }

  if (!cmp_fn) {
    g_error(STACK_ERROR, "No comparison function provided");
    return false;
  }

  GenericStack *aux = (*st)->next;

  if (!aux) {
    g_warn(STACK_STATUS, "Stack is empty");
    return false;
  }

  while (aux != NULL) {
    if (cmp_fn(aux->data, data)) {
      if (found_node) *found_node = aux;
      g_debug(STACK_STATUS, "Found stack entry with same data");
      return true;
    }
    aux = aux->next;
  }
  
  g_warn(STACK_STATUS, "Could not find entry in stack");
  return false;
}

bool export_st_to_disk(GenericStack **st, char* path, write_fallback_fn fn) {
  if (!st || !*st) {
    g_error(STACK_ERROR, "Trying to export a non initialized stack");
    return false;
  }

  FILE *fp = fopen(path, "wb");
  if (!fp) {
    g_error(STACK_ERROR, "Could not open file to export stack");
    return false;
  }

  GenericStack *aux = (*st)->next;

  while (aux != NULL) {
    fn(fp, aux->data);
    aux = aux->next;
  }

  fclose(fp);
  return true;
}

bool read_st_from_disk(GenericStack **st, char* path, read_fallback_fn fn) {
  if (!st || !*st) {
    g_error(STACK_ERROR, "Trying to read into a non initialized stack");
    return false;
  }

  FILE *fp = fopen(path, "rb");
  if (!fp) {
    g_error(STACK_ERROR, "Could not open file to read stack");
    return false;
  }

  while (!feof(fp)) {
    void *data = allocate((*st)->pool, (*st)->data_size);
    fn(fp, data);
    push_st(st, data);
    deallocate((*st)->pool, data);
  }

  fclose(fp);
  return true;
}
