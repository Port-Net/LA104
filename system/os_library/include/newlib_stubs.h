#pragma once
// Include this header in exactly ONE source file of an application.
//
// Since newlib 4.x (arm-none-eabi-gcc 14), anything touching newlib's
// reentrancy structure (_impure_ptr) - e.g. rand()/srand(), strtol(), errno
// set by libm functions such as powf()/logf() - pulls in newlib's default
// structure, which is initialized with the stdio streams. That drags in the
// whole stdio + malloc machinery, which needs _sbrk/_read/_write/_close/_lseek
// syscalls that LA104 applications do not have.
// Here the application gets its own, empty reentrancy structure (288 bytes),
// so newlib's default is not linked. strtol, rand, errno etc. work normally.

#include <stdlib.h>
#include <reent.h>

#if defined(__arm__) && defined(__NEWLIB__)

#ifdef __cplusplus
extern "C" {
#endif

static struct _reent _app_reent;
struct _reent* _impure_ptr = &_app_reent;

static unsigned long long _app_rand_next = 1;

// Same generator as newlib's rand(): 64-bit LCG, RAND_MAX = 0x7fffffff
void srand(unsigned int seed)
{
    _app_rand_next = seed;
}

int rand(void)
{
    _app_rand_next = _app_rand_next * 6364136223846793005ULL + 1;
    return (int)((_app_rand_next >> 32) & 0x7fffffff);
}

// newlib 4.6 setjmp refers to the ARM EHABI personality routine, which pulls
// in the C++ unwinder and with it abort/raise/malloc. Never called: the
// applications are built without exceptions.
void __aeabi_unwind_cpp_pr0(void)
{
}

int* __errno(void)
{
    static int _app_errno = 0;
    return &_app_errno;
}

#ifdef __cplusplus
}

// assert(): newlib prints the message with fiprintf(stderr), i.e. stdio
#include "library.h"
extern "C" void __assert_func(const char* file, int line, const char* func, const char* expr)
{
    BIOS::DBG::Print("Assertion failed in %s [%d]: %s\n", file, line, expr);
    while (1);
}
#endif

#endif
