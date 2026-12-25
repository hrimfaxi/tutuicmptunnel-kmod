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
  CHECK(ktuctl_classify_delete(true, true) == KTUCTL_DELETE_BOTH);
  CHECK(ktuctl_classify_delete(true, false) == KTUCTL_DELETE_PARTIAL);
  CHECK(ktuctl_classify_delete(false, true) == KTUCTL_DELETE_PARTIAL);
  CHECK(ktuctl_classify_delete(false, false) == KTUCTL_DELETE_NOT_FOUND);

  if (failures)
    return 1;
  printf("ok\n");
  return 0;
}
