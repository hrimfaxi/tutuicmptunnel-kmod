#include <stdint.h>
#include <stdio.h>

#include "tuparser.h"

static int failures;

#define CHECK(cond)                                                                                                            \
  do {                                                                                                                         \
    if (!(cond)) {                                                                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                          \
      failures++;                                                                                                              \
    }                                                                                                                          \
  } while (0)

int main(void) {
  uint16_t v = 0;

  CHECK(parse_sport("1234", &v) == 0 && v == 1234);
  CHECK(parse_port("1234", &v) == 0 && v == 1234);

  /* Port 0 is "not used"/reserved: rejected by both helpers. */
  CHECK(parse_sport("0", &v) != 0);
  CHECK(parse_port("0", &v) != 0);

  CHECK(parse_sport("65536", &v) != 0);
  CHECK(parse_port("-1", &v) != 0);

  if (failures) {
    fprintf(stderr, "%d failure(s)\n", failures);
    return 1;
  }

  puts("ok");
  return 0;
}
