#include "test.h"
#include <arpa/inet.h>
#include <callee.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>

#define TEST(c)                                                                \
  do {                                                                         \
    if (!(c))                                                                  \
      t_error("%s failed\n", #c);                                              \
  } while (0)

static int fd = -1;

// Blocks in a receive on a socket nothing ever sends to, so this task stays
// parked here, in the middle of the receive.
callee_callback_code_t exports_test_simple_i_hold(void) {
  fd = socket(AF_INET, SOCK_DGRAM, 0);
  TEST(fd >= 0);
  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = 0;
  TEST(bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == 0);

  char buf[16];
  recvfrom(fd, buf, sizeof(buf), 0, NULL, NULL);
  __builtin_trap();
}

callee_callback_code_t
exports_test_simple_i_hold_callback(callee_event_t *event) {
  (void)event;
  __builtin_trap();
}

// Runs while `hold` is blocked receiving on `fd`. A blocking receive here has
// to wait for that one to finish, and a sync task can't wait.
void exports_test_simple_i_barge_in(void) {
  char buf[16];
  recvfrom(fd, buf, sizeof(buf), 0, NULL, NULL);
}
