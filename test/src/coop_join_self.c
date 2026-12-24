#include "test.h"
#include <errno.h>
#include <pthread.h>

// A thread that joins itself gets `EDEADLK` instead of waiting forever for its
// own exit. The child joins itself through the handle its creator stored, which
// it can read before its first switch point.

#define TEST(c)                                                                \
  do {                                                                         \
    if (!(c))                                                                  \
      t_error("%s failed\n", #c);                                              \
  } while (0)

static pthread_t handle;
static volatile int child_rc = -1;

static void *child(void *arg) {
  (void)arg;
  child_rc = pthread_join(handle, NULL);
  return NULL;
}

int main(void) {
  TEST(pthread_join(pthread_self(), NULL) == EDEADLK);

  TEST(pthread_create(&handle, NULL, child, NULL) == 0);
  TEST(pthread_join(handle, NULL) == 0);
  TEST(child_rc == EDEADLK);
  return t_status;
}
