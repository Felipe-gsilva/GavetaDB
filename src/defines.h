#ifndef _DEFINES_H
#define _DEFINES_H

#ifdef _WIN32
// include semaphore alternative for windows
#include <windows.h>
#define sem_t HANDLE
#define sem_init(sem, pshared, value) (*(sem) = CreateSemaphore(NULL, value, 1, NULL))
#define sem_wait(sem) WaitForSingleObject(*(sem), INFINITE)
#define sem_post(sem) ReleaseSemaphore(*(sem), 1, NULL)
#define sem_destroy(sem) CloseHandle(*(sem))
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
