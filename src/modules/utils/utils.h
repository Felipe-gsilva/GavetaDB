#ifndef _UTILS
#define _UTILS

#include "../../defines.h"

void sleep_ms(u32 ms);

u32 abs_diff(u32 a, u32 b);

char *sanitize_str(char *str);

// Creates `path` and any missing parent directories (like `mkdir -p`).
// Accepts '/' as separator on every platform.
bool make_dirs(const char *path);

typedef void (*list_dir_cb)(const char *file_name, void *ctx);

// Calls `cb` with the name (not the full path) of every entry in `dir` whose
// name ends with `suffix`. Pass NULL or "" to match everything.
// Returns false if the directory could not be opened.
bool list_dir(const char *dir, const char *suffix, list_dir_cb cb, void *ctx);

#endif
