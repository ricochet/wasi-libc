#include "test.h"
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

// A thread that holds a spinlock and then switches away (here by sleeping or
// yielding) must get to run again and release it while another thread waits
// in `pthread_spin_lock`. With cooperative threads that only happens if the
// waiter switches away while it spins.

#define TEST(c)                                                                \
  do {                                                                         \
    if (!(c))                                                                  \
      t_error("%s failed\n", #c);                                              \
  } while (0)

#define NTHREADS 4
#define ITERS 50

static pthread_spinlock_t lock;
static volatile int held;
static int counter;

static void *sleeping_holder(void *arg) {
  (void)arg;
  TEST(pthread_spin_lock(&lock) == 0);
  held = 1;
  usleep(1000);
  TEST(pthread_spin_unlock(&lock) == 0);
  return NULL;
}

static void *incrementer(void *arg) {
  (void)arg;
  for (int i = 0; i < ITERS; i++) {
    TEST(pthread_spin_lock(&lock) == 0);
    int v = counter;
    sched_yield();
    counter = v + 1;
    TEST(pthread_spin_unlock(&lock) == 0);
  }
  return NULL;
}

int main(void) {
  TEST(pthread_spin_init(&lock, PTHREAD_PROCESS_PRIVATE) == 0);

  // Wait until the new thread holds the lock and is asleep, then contend.
  pthread_t t;
  TEST(pthread_create(&t, NULL, sleeping_holder, NULL) == 0);
  while (!held)
    sched_yield();
  TEST(pthread_spin_trylock(&lock) == EBUSY);
  TEST(pthread_spin_lock(&lock) == 0);
  TEST(pthread_spin_unlock(&lock) == 0);
  TEST(pthread_join(t, NULL) == 0);

  // Several threads yield inside the critical section; the lock must still
  // exclude the others.
  pthread_t ts[NTHREADS];
  for (int i = 0; i < NTHREADS; i++)
    TEST(pthread_create(&ts[i], NULL, incrementer, NULL) == 0);
  for (int i = 0; i < NTHREADS; i++)
    TEST(pthread_join(ts[i], NULL) == 0);
  TEST(counter == NTHREADS * ITERS);

  TEST(pthread_spin_destroy(&lock) == 0);
  return t_status;
}
