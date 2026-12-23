#include "test.h"
#include <callee.h>
#include <stdint.h>
#include <unistd.h>
#include <wasi/libc.h>

#define TEST(c)                                                                \
  do {                                                                         \
    if (!(c))                                                                  \
      t_error("%s failed\n", #c);                                              \
  } while (0)

#define PARK_CONTEXT ((void *)0xc0ffee00)
#define BARGE_CONTEXT ((void *)0x0bad0bad)

static int fds[2] = {-1, -1};

static void init(void) {
  if (fds[0] < 0)
    TEST(pipe(fds) == 0);
}

// Sets its task context, then blocks in the middle of the task in `read`, so
// no task hook runs until it returns. Returns the task context it sees after
// resuming.
callee_callback_code_t exports_test_simple_i_park(void) {
  init();
  __wasilibc_task_context_set(PARK_CONTEXT);
  char c;
  TEST(read(fds[0], &c, 1) == 1);
  exports_test_simple_i_park_return(
      (uint32_t)(uintptr_t)__wasilibc_task_context_get());
  return CALLEE_CALLBACK_CODE_EXIT;
}

callee_callback_code_t
exports_test_simple_i_park_callback(callee_event_t *event) {
  (void)event;
  __builtin_trap();
}

#define YIELD_CONTEXT ((void *)0x5ca1ab1e)

// Sets its task context and yields back to the event loop between callbacks,
// so the context is saved and restored by the task hook. Returns the task
// context it sees in the callback.
callee_callback_code_t exports_test_simple_i_yield_with_context(void) {
  __wasilibc_task_context_set(YIELD_CONTEXT);
  return CALLEE_CALLBACK_CODE_YIELD;
}

callee_callback_code_t
exports_test_simple_i_yield_with_context_callback(callee_event_t *event) {
  TEST(event->event == CALLEE_EVENT_NONE);
  exports_test_simple_i_yield_with_context_return(
      (uint32_t)(uintptr_t)__wasilibc_task_context_get());
  return CALLEE_CALLBACK_CODE_EXIT;
}

// Runs while `park` or `yield-with-context` is blocked. Returns the task
// context it sees on entry, then sets its own.
uint32_t exports_test_simple_i_barge_in(void) {
  uint32_t seen = (uint32_t)(uintptr_t)__wasilibc_task_context_get();
  __wasilibc_task_context_set(BARGE_CONTEXT);
  return seen;
}

void exports_test_simple_i_release(void) {
  init();
  TEST(write(fds[1], "x", 1) == 1);
}

uint32_t exports_test_simple_i_t_status(void) { return t_status; }
