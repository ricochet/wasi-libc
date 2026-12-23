#include "test.h"
#include <caller.h>

#define TEST(c)                                                                \
  do {                                                                         \
    if (!(c))                                                                  \
      t_error("%s failed\n", #c);                                              \
  } while (0)

int main() {
  caller_subtask_status_t status = test_simple_i_hold();
  TEST(CALLER_SUBTASK_STATE(status) == CALLER_SUBTASK_STARTED);

  // Expected to trap.
  test_simple_i_barge_in();
  t_error("barge-in returned\n");
  return 1;
}
