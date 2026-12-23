#include "pthread_impl.h"
#include <errno.h>
#ifdef __wasi_cooperative_threads__
#include <wasi/api.h>
#endif

int pthread_spin_lock(pthread_spinlock_t *s)
{
#ifdef __wasi_cooperative_threads__
	/* With cooperative threads the holder only runs, and so can only release
	 * the lock, when this thread switches away. Spinning without a switch
	 * point never sees the lock released. */
	while (*(volatile int *)s || a_cas(s, 0, EBUSY)) wasip3_thread_yield();
#else
	while (*(volatile int *)s || a_cas(s, 0, EBUSY)) a_spin();
#endif
	return 0;
}
