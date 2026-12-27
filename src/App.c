#include "App.h"

#define CONFIG_DIR "assets/configs"

App app;
extern log_level min_log_level;
extern bool debug;

bool set_envvar(const char *mode) {
  if (strcmp(mode, "Debug") == 0 || strcmp(mode, "DEBUG") == 0) {
    debug = true;
    return true;
  }

  debug = false;
  return false;
}

void init_app(void) {
  init_mem(MB * 16);
  app.btrees = darray_create(sizeof(BTree), 4, USE_GLOBAL_MEMORY_POOL);
  min_log_level = INFO;
}

void clear_app(void) {
  for (u32 i = 0; i < app.btrees->size; i++) {
    BTree *btree = darray_get_pointer(app.btrees, i);
    clear_btree(btree);
  }
  darray_destroy(app.btrees);
  clear_mem();
}

void cli(void) {
  char command[STRING_BUFFER_SIZE];
  while (true) {
    printf("gaveta-db> ");
    if (!fgets(command, STRING_BUFFER_SIZE, stdin)) {
      printf("\n");
      break;
    }
    // remove newline character
    command[strcspn(command, "\n")] = 0;
    if (strcmp(command, "exit") == 0 || strcmp(command, "quit") == 0) {
      break;
    } else if (strcmp(command, "list") == 0) {
      printf("Loaded BTrees:\n");
      for (u32 i = 0; i < app.btrees->size; i++) {
        BTree *btree = darray_get_pointer(app.btrees, i);
        printf("  [%d] %s with root RRN: %d\n", i, btree->config.name,
               btree->root ? btree->root->rrn : -1);
      }
    } else if (strstr(command, "insert")) {
      if (strlen(command) < strlen("insert 0"))  {
        printf("Error: use command ");
        printf("insert [0 - %d] ...  - Insert 0 {data}\n", app.btrees->size - 1);
      }
      continue;
    } else if (strcmp(command, "clear") == 0) {
#ifdef _WIN32
      system("cls");
#else
      system("clear");
#endif
    } else if (strcmp(command, "help") == 0 || strcmp(command, "h") == 0 ||
               strcmp(command, "?") == 0) {
      printf("Available commands:\n");
      printf("  list           - List all loaded BTrees\n");
      printf("  help, h, ?     - Show this help message\n");
      printf("  clear          - Clear the console screen\n");
      printf("  exit, quit     - Exit the application\n");
      printf("  insert [0 - %d] ...  - Insert 0 {data}\n", app.btrees->size - 1);
    } else {
      printf("Unknown command: %s\n", command);
    }
  }
}

static void load_btree_config(const char *config_file, void *ctx) {
  (void)ctx;
  char full_path[BIG_STR_BUFF_SIZE];
  snprintf(full_path, sizeof(full_path), "%s/%s", CONFIG_DIR, config_file);
  BTree *btree = create_btree(full_path);
  if (btree) {
    darray_push(app.btrees, btree);
    g_info("BTree loaded from config: %s", config_file);
  } else {
    g_error(DEFAULT_STATUS, "Failed to create BTree from config: %s",
            config_file);
  }
}

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;
  init_app();
  if (!list_dir(CONFIG_DIR, ".conf", load_btree_config, NULL)) {
    g_error(FILE_OPEN_ERROR, "Could not open " CONFIG_DIR);
    return -1;
  }
  cli();
  clear_app();
  return 0;
}
