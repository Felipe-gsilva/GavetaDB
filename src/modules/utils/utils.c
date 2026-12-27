#include "utils.h"
#include <errno.h>

#ifdef _WIN32
#include <direct.h>
#define make_dir(path) _mkdir(path)
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#define make_dir(path) mkdir(path, 0755)
#endif

#ifdef _WIN32
void sleep_ms(u32 ms) { Sleep(ms); }
#else
void sleep_ms(u32 ms) { usleep(ms * 1000); }
#endif

u32 abs_diff(u32 a, u32 b) { return a > b ? a - b : b - a; }

char *sanitize_str(char *str) {
  if (!str) {
    return NULL;
  }
  for (size_t i = 0; i < strlen(str); i++) {
    if (str[i] == '\n') {
      str[i] = ' ';
    }
  }

  return str;
}

bool make_dirs(const char *path) {
  if (!path) {
    return false;
  }
  char buf[BIG_STR_BUFF_SIZE + 32];
  size_t len = strlen(path);
  if (len == 0 || len >= sizeof(buf)) {
    return false;
  }
  memcpy(buf, path, len + 1);

  // Create each parent in turn, then the full path (i == len).
  for (size_t i = 1; i <= len; i++) {
    if (buf[i] != '/' && buf[i] != '\\' && buf[i] != '\0') {
      continue;
    }
    char sep = buf[i];
    buf[i] = '\0';
    if (make_dir(buf) != 0 && errno != EEXIST) {
      return false;
    }
    buf[i] = sep;
  }
  return true;
}

static bool has_suffix(const char *name, const char *suffix) {
  if (!suffix || !*suffix) {
    return true;
  }
  size_t name_len = strlen(name);
  size_t suffix_len = strlen(suffix);
  return name_len >= suffix_len &&
         strcmp(name + name_len - suffix_len, suffix) == 0;
}

#ifdef _WIN32
bool list_dir(const char *dir, const char *suffix, list_dir_cb cb, void *ctx) {
  if (!dir || !cb) {
    return false;
  }
  char pattern[BIG_STR_BUFF_SIZE];
  if (snprintf(pattern, sizeof(pattern), "%s\\*", dir) >= (int)sizeof(pattern)) {
    return false;
  }
  WIN32_FIND_DATAA entry;
  HANDLE handle = FindFirstFileA(pattern, &entry);
  if (handle == INVALID_HANDLE_VALUE) {
    return false;
  }
  do {
    if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
        has_suffix(entry.cFileName, suffix)) {
      cb(entry.cFileName, ctx);
    }
  } while (FindNextFileA(handle, &entry));
  FindClose(handle);
  return true;
}
#else
bool list_dir(const char *dir, const char *suffix, list_dir_cb cb, void *ctx) {
  if (!dir || !cb) {
    return false;
  }
  DIR *handle = opendir(dir);
  if (!handle) {
    return false;
  }
  struct dirent *entry;
  while ((entry = readdir(handle))) {
    if (entry->d_name[0] != '.' && has_suffix(entry->d_name, suffix)) {
      cb(entry->d_name, ctx);
    }
  }
  closedir(handle);
  return true;
}
#endif
