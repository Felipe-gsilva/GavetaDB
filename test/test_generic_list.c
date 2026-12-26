#include "test_generic_list.h"
#include "../src/modules/memory/mem.h"

bool test_generic_linkedlist(void) {
  init_mem(MB);

  GenericLinkedList *ll = NULL;
  init_ll(&ll, sizeof(int), USE_GLOBAL_MEMORY_POOL);
  assert(is_ll_empty(&ll) == true);

  int val1 = 10;
  int val2 = 20;
  int val3 = 30;

  insert_ll(&ll, &val1);
  insert_ll(&ll, &val2);
  insert_ll(&ll, &val3);

  assert(is_ll_empty(&ll) == false);
  assert(get_ll_size(&ll) == 3);

  int *found = NULL;
  int search_val = 20;
  assert(search_ll(&ll, &search_val, compare_ints, (void **)&found));
  assert(found && *found == search_val);

  // insert_ll pushes at the head, so the last inserted value comes out first
  int removed = 0;
  assert(remove_ll(&ll, &removed));
  assert(removed == val3);
  assert(get_ll_size(&ll) == 2);

  assert(clear_ll(&ll));
  assert(ll == NULL);

  clear_mem();
  printf("Generic LinkedList tests passed!\n");
  return true;
}
