#include <unistd.h>
#include <stdarg.h>
#include <stdint.h>
#define __intptr_t intptr_t
#include "include/compiler.h"
typedef void (*sighandler_t)(int);
#define getmode as68_getmode
#define lrealloc realloc
#define lmalloc malloc
