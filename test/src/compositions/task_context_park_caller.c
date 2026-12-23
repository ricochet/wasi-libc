#include "test.h"
#include <caller.h>

#define TEST(c)                                                                \
  do {                                                                         \
    if (!(c))                                                                  \
      t_error("%s failed\n", #c);                                              \
  } while (0)

static void wait_for(caller_subtask_t subtask) {
  caller_waitable_set_t set = caller_waitable_set_new();
  caller_waitable_join(subtask, set);
  caller_event_t event;
  caller_waitable_set_wait(set, &event);
  TEST(event.event == CALLER_EVENT_SUBTASK);
  TEST(event.code == CALLER_SUBTASK_RETURNED);
  caller_waitable_join(subtask, 0);
  caller_waitable_set_drop(set);
  caller_subtask_drop(subtask);
}

int main(void) {
  uint32_t park_context = 0;
  caller_subtask_status_t status = test_simple_i_park(&park_context);
  TEST(CALLER_SUBTASK_STATE(status) == CALLER_SUBTASK_STARTED);
  caller_subtask_t subtask = CALLER_SUBTASK_HANDLE(status);

  // A task that starts while `park` is blocked starts with no task context,
  // and the one it sets doesn't reach `park`.
  TEST(test_simple_i_barge_in() == 0);
  test_simple_i_release();
  wait_for(subtask);
  TEST(park_context == 0xc0ffee00);

  // The same between two callbacks of a task, where the task hook saves and
  // restores the context.
  uint32_t yield_context = 0;
  status = test_simple_i_yield_with_context(&yield_context);
  TEST(CALLER_SUBTASK_STATE(status) == CALLER_SUBTASK_STARTED);
  TEST(test_simple_i_barge_in() == 0);
  wait_for(CALLER_SUBTASK_HANDLE(status));
  TEST(yield_context == 0x5ca1ab1e);

  return t_status + test_simple_i_t_status();
}
