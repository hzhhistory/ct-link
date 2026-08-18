#include "ctl_lock.h"

#include <string.h>
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L) && !defined(__STDC_NO_ATOMICS__)
#include <stdatomic.h>
#define CTL_HAS_ATOMIC 1
#else
#define CTL_HAS_ATOMIC 0
#endif
#if !CTL_HAS_ATOMIC && defined(_WIN32)
#include <windows.h>
#define CTL_HAS_WIN_SPINLOCK 1
#else
#define CTL_HAS_WIN_SPINLOCK 0
#endif
#if !CTL_HAS_ATOMIC && !CTL_HAS_WIN_SPINLOCK && (defined(__GNUC__) || defined(__clang__))
#define CTL_HAS_GNU_SPINLOCK 1
#else
#define CTL_HAS_GNU_SPINLOCK 0
#endif
#if !CTL_HAS_ATOMIC && !CTL_HAS_WIN_SPINLOCK && !CTL_HAS_GNU_SPINLOCK
#error "No synchronization backend available for ct_unpack_port_set/get."
#endif

static CT_UNPACK_PORT_T g_unpack_port = {0};
#if CTL_HAS_ATOMIC
static atomic_flag g_unpack_port_guard = ATOMIC_FLAG_INIT;
#elif CTL_HAS_WIN_SPINLOCK
static volatile LONG g_unpack_port_guard = 0;
#elif CTL_HAS_GNU_SPINLOCK
static volatile int g_unpack_port_guard = 0;
#endif

static void ct_unpack_port_guard_lock(void)
{
#if CTL_HAS_ATOMIC
    while (atomic_flag_test_and_set_explicit(&g_unpack_port_guard, memory_order_acquire)) {
    }
#elif CTL_HAS_WIN_SPINLOCK
    while (InterlockedExchange(&g_unpack_port_guard, 1) == 1) {
        Sleep(0);
    }
#elif CTL_HAS_GNU_SPINLOCK
    while (__sync_lock_test_and_set(&g_unpack_port_guard, 1)) {
    }
#endif
}

static void ct_unpack_port_guard_unlock(void)
{
#if CTL_HAS_ATOMIC
    atomic_flag_clear_explicit(&g_unpack_port_guard, memory_order_release);
#elif CTL_HAS_WIN_SPINLOCK
    InterlockedExchange(&g_unpack_port_guard, 0);
#elif CTL_HAS_GNU_SPINLOCK
    __sync_lock_release(&g_unpack_port_guard);
#endif
}

void ct_unpack_port_set(const CT_UNPACK_PORT_T *port)
{
    ct_unpack_port_guard_lock();
    if (port == NULL) {
        memset(&g_unpack_port, 0, sizeof(g_unpack_port));
        ct_unpack_port_guard_unlock();
        return;
    }

    g_unpack_port = *port;
    ct_unpack_port_guard_unlock();
}

void ct_unpack_port_get(CT_UNPACK_PORT_T *port_out)
{
    if (port_out == NULL) {
        return;
    }

    ct_unpack_port_guard_lock();
    *port_out = g_unpack_port;
    ct_unpack_port_guard_unlock();
}
