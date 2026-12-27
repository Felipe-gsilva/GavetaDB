#include "config.h"
#include "../log/log.h"
#include "../utils/utils.h"
#include "../../App.h"
#include "../schema/schema.h"

extern App app;

// Example btree.conf file
// {
//   "btree_name": "DefaultTree",
//   "order": 32,
//   "index_file": "default.idx",
//   "data_file": "default.dat",
//   "schema": {
//     "id": "number",
//     "name": "string",
//     "value": "number"
//   },
// }

static char* end_str(char *str) {
  for (size_t i = 0; i < strlen(str); i++) {
    if (str[i] == '"' || str[i] == ':' || str[i] == '\n' || str[i] == ' ') {
      str[i] = '\0';
    }
  }
  return str;
}

// widths must stay below STRING_BUFFER_SIZE
#define CONFIG_PAIR_FMT " %127[^:]: %127s"
_Static_assert(STRING_BUFFER_SIZE >= 128, "CONFIG_PAIR_FMT widths overflow the buffers");

// copies the text between the first pair of double quotes in src into dst
static void unquote(const char *src, char *dst, size_t dst_size) {
  const char *start = strchr(src, '"');
  start = start ? start + 1 : src;
  size_t len = strcspn(start, "\"");
  if (len >= dst_size)
    len = dst_size - 1;
  memcpy(dst, start, len);
  dst[len] = '\0';
}

// Reads the columns of a "schema": { ... } block. key/value are the caller's
// buffers. When the block is followed by another pair, that pair has already
// been consumed from fp: it is left in key/value and *pending is set so the
// caller can process it instead of reading again.
static bool read_schema(FILE *fp, btree_config *cfg, char *key, char *value, bool *pending) {
  *pending = false;
  init_hash_table(&cfg->schema, sizeof(ColumnMetadata), USE_GLOBAL_MEMORY_POOL);

  // empty block: "schema": {}
  if (strchr(value, '}'))
    return true;

  while (true) {
    int f = fscanf(fp, CONFIG_PAIR_FMT, key, value);
    if (f == EOF)
      break;
    if (strchr(key, '}')) {
      // end of the block; a full match means the next pair came along with it
      *pending = (f == 2);
      break;
    }
    if (f != 2)
      break;

    char column[STRING_BUFFER_SIZE];
    unquote(key, column, sizeof(column));
    printf("Key: %s, Value: %s\n", column, value);
    // put_ht copies the data, so the metadata can live on the stack
    ColumnMetadata cm = {0};
    // if value not in acceptable SchemaTypes, do not put and throw error
    // TODO
    if (!put_ht(&cfg->schema, column, &cm)) {
      g_error(HASH_TABLE_ERROR, "Could not insert %s into schema config", column);
      return false;
    }
  }

  return true;
}

bool read_btree_config(const char *file_name, btree_config *cfg) {
  assert(cfg != NULL && file_name != NULL);
  FILE *fp = fopen(file_name, "r");
  char key[STRING_BUFFER_SIZE], value[STRING_BUFFER_SIZE];

  if (!fp) {
    g_error(FILE_OPEN_ERROR, "Could not open %s", file_name);
    return false;
  }

  // load cfg
  bool pending = false; // key/value already hold a pair read by read_schema
  while (true) {
    if (!pending && fscanf(fp, CONFIG_PAIR_FMT, key, value) != 2)
      break;
    pending = false;
    printf("Key: %s, Value: %s\n", key, value);

    if (strstr(key, "order"))
      cfg->order = atoi(value);
    else if (strstr(key, "index_file"))
      sprintf(cfg->index_file, "%s", end_str(value + 1));
    else if (strstr(key, "data_file"))
      sprintf(cfg->data_file, "%s", end_str(value + 1)); 
    else if (strstr(key, "idx_free_rrn_address"))
      sprintf(cfg->idx_free_rrn_address, "%s", end_str(value + 1));
    else if (strstr(key, "data_free_rrn_address"))
      sprintf(cfg->data_free_rrn_address, "%s", end_str(value + 1));
    else if (strstr(key, "schema_size"))
      cfg->schema_size = atoi(value);
    else if (strstr(key, "schema")) {
      if (!read_schema(fp, cfg, key, value, &pending)) {
        fclose(fp);
        return false;
      }
    } else if (strstr(key, "btree_name")) 
      sprintf(cfg->name, "%s", end_str(value + 1));
  }

  if (fclose(fp) != 0) {
    g_error(FILE_CLOSE_ERROR, "Could not close %s", file_name);
    return false;
  }

  char public_dir[BIG_STR_BUFF_SIZE + 32];
  snprintf(public_dir, sizeof(public_dir), "assets/public/%s", cfg->name);
  if (!make_dirs(public_dir)) {
    g_error(DEFAULT_STATUS, "Could not create directory %s", public_dir);
    return false;
  }

  if (cfg->order <= 0 || cfg->order >= 100) cfg->order = 20;
  
  if (cfg->schema_size == 0) cfg->schema_size = sizeof(key);

  if (strlen(cfg->name) <= 0) return false;

  sprintf(cfg->index_file, "assets/public/%s/BTree.idx", cfg->name);
  sprintf(cfg->data_file, "assets/public/%s/BTree.dat", cfg->name);

  if (strlen(cfg->idx_free_rrn_address) == 0)
    sprintf(cfg->idx_free_rrn_address, "assets/public/%s/idx_free_rrn.addr", cfg->name);

  if (strlen(cfg->data_free_rrn_address) == 0)
    sprintf(cfg->data_free_rrn_address, "assets/public/%s/data_free_rrn.addr", cfg->name);

  g_info("Btree config file for %s loaded", cfg->name);
  return true;
}

bool write_btree_config(const char *file_name, btree_config *cfg){
  assert(cfg && file_name);
  FILE *fp = fopen(file_name, "a");

  fclose(fp);
  return true;
}
