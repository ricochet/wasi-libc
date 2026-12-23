#include "test.h"
#include <pthread.h>
#include <string.h>

// `pthread_create` must store the new thread's handle before the thread
// starts running, since the thread may read it before its first switch point.

#define TEST(c)                                                                \
  do {                                                                         \
    if (!(c))                                                                  \
      t_error("%s failed\n", #c);                                              \
  } while (0)

static pthread_t handle;
static volatile int saw_handle = -1;

static void *child(void *arg) {
  (void)arg;
  saw_handle = pthread_equal(pthread_self(), handle);
  return NULL;
}

int main(void) {
  memset(&handle, 0, sizeof handle);
  TEST(pthread_create(&handle, NULL, child, NULL) == 0);
  TEST(pthread_join(handle, NULL) == 0);
  TEST(saw_handle > 0);
  return t_status;
}
