#include <stdio.h>

#include "tuctl.h"

static int failures;

#define CHECK(cond)                                                                                                            \
  do {                                                                                                                         \
    if (!(cond)) {                                                                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                          \
      failures++;                                                                                                              \
    }                                                                                                                          \
  } while (0)

int main(void) {
  CHECK(ktuctl_server_add_clears_xor(false, true, 4));
  CHECK(!ktuctl_server_add_clears_xor(true, true, 4));
  CHECK(!ktuctl_server_add_clears_xor(false, false, 4));
  CHECK(!ktuctl_server_add_clears_xor(false, true, 0));
  CHECK(!ktuctl_server_add_clears_xor(true, false, 0));

  if (failures)
    return 1;
  printf("ok\n");
  return 0;
}
