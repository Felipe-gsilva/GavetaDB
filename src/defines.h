#ifndef _DEFINES_H
#define _DEFINES_H

#ifdef _WIN32
// Minimal POSIX semaphore shim on top of Win32 semaphores.
// Same contract as <semaphore.h>: every function returns 0 on success, -1 on failure.
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOMINMAX
#include <windows.h>
#include <limits.h>
#undef ERROR // wingdi.h macro, clashes with log_level

typedef HANDLE sem_t;

static inline int sem_init(sem_t *sem, int pshared, unsigned int value) {
  (void)pshared;
  *sem = CreateSemaphoreA(NULL, (LONG)value, LONG_MAX, NULL);
  return *sem ? 0 : -1;
}
static inline int sem_wait(sem_t *sem) {
  return WaitForSingleObject(*sem, INFINITE) == WAIT_OBJECT_0 ? 0 : -1;
}
static inline int sem_post(sem_t *sem) {
  return ReleaseSemaphore(*sem, 1, NULL) ? 0 : -1;
}
static inline int sem_destroy(sem_t *sem) {
  return CloseHandle(*sem) ? 0 : -1;
}
#else
#include <semaphore.h>
#endif

#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// in bytes
#define MAX_ADDRESS 4096
#define STRING_BUFFER_SIZE 128
#define BIG_STR_BUFF_SIZE 1024

typedef unsigned char byte;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

#endif
