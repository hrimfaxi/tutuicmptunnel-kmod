#include <stdio.h>
#include <string.h>

#include "user_info_util.h"

static int failures;

#define CHECK(cond)                                                                                                            \
  do {                                                                                                                         \
    if (!(cond)) {                                                                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                          \
      failures++;                                                                                                              \
    }                                                                                                                          \
  } while (0)

int main(void) {
  struct user_info a = {.dport = 0x1234, .xor_key_len = 4, .xor_key = {1, 2, 3, 4}};
  struct user_info b = a;

  memset(&a.address, 0x11, sizeof(a.address));
  b.address = a.address;

  CHECK(!tuctl_user_info_data_changed(&a, &b));

  /* Comment changes do not affect sessions. */
  memcpy(b.comment, "new comment", 11);
  CHECK(!tuctl_user_info_data_changed(&a, &b));

  /* Obsolete icmp_id field does not affect sessions. */
  b.icmp_id = 0x5678;
  CHECK(!tuctl_user_info_data_changed(&a, &b));

  b = a;
  b.dport = 0x4321;
  CHECK(tuctl_user_info_data_changed(&a, &b));

  b = a;
  b.address.s6_addr[15] ^= 1;
  CHECK(tuctl_user_info_data_changed(&a, &b));

  b = a;
  b.xor_key_len = 5;
  CHECK(tuctl_user_info_data_changed(&a, &b));

  b = a;
  b.xor_key[0] ^= 0xff;
  CHECK(tuctl_user_info_data_changed(&a, &b));

  if (failures) {
    fprintf(stderr, "%d failure(s)\n", failures);
    return 1;
  }

  puts("ok");
  return 0;
}
