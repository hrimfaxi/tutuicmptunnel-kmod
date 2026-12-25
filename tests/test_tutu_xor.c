#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "tutu_xor.h"

static int failures;

#define CHECK(cond)                                                                                                            \
  do {                                                                                                                         \
    if (!(cond)) {                                                                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                          \
      failures++;                                                                                                              \
    }                                                                                                                          \
  } while (0)

static void check_payload(const uint8_t *input, const uint8_t *key, uint32_t key_len, uint32_t key_start, const char *expected_hex) {
  uint8_t  buf[32];
  size_t   len = strlen(expected_hex) / 2;
  uint32_t start = key_start;
  uint8_t  expected[32];

  CHECK(len <= sizeof(buf));
  if (len > sizeof(buf)) {
    return;
  }
  memcpy(buf, input, len);
  for (size_t i = 0; i < len; i++) {
    int hi = tutu_xor_hexval(expected_hex[i * 2]);
    int lo = tutu_xor_hexval(expected_hex[i * 2 + 1]);
    expected[i] = (uint8_t) ((hi << 4) | lo);
  }

  tutu_xor_payload(buf, (uint32_t) len, key, key_len, start);
  CHECK(memcmp(buf, expected, len) == 0);
}

int main(void) {
  uint8_t key[TUTU_XOR_KEY_MAX];
  uint8_t key_len = 0;
  const uint8_t key4[] = {0x01, 0x02, 0x03, 0x04};
  const uint8_t key1[] = {0xaa};
  const uint8_t key3[] = {0xde, 0xad, 0xbe};
  const uint8_t input[] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a};

  /* Parsing. */
  CHECK(tutu_xor_parse_hex("01aAbB", key, &key_len, sizeof(key)) == 0);
  CHECK(key_len == 3);
  CHECK(key[0] == 0x01 && key[1] == 0xaa && key[2] == 0xbb);
  CHECK(tutu_xor_parse_hex("", key, &key_len, sizeof(key)) == -EINVAL);
  CHECK(tutu_xor_parse_hex("0", key, &key_len, sizeof(key)) == -EINVAL);
  CHECK(tutu_xor_parse_hex("0g", key, &key_len, sizeof(key)) == -EINVAL);
  {
    char too_long[2 * TUTU_XOR_KEY_MAX + 3];
    memset(too_long, 'a', sizeof(too_long) - 1);
    too_long[sizeof(too_long) - 1] = '\0';
    CHECK(tutu_xor_parse_hex(too_long, key, &key_len, sizeof(key)) == -E2BIG);
  }
  {
    char max_hex[2 * TUTU_XOR_KEY_MAX + 1];
    memset(max_hex, 'a', sizeof(max_hex) - 1);
    max_hex[sizeof(max_hex) - 1] = '\0';
    CHECK(tutu_xor_parse_hex(max_hex, key, &key_len, sizeof(key)) == 0);
    CHECK(key_len == TUTU_XOR_KEY_MAX);
  }

  /* Key-start vectors computed from the formula in kmod/tutu.c. */
  CHECK(tutu_xor_key_start(0x1234, 0, TUTU_XOR_DIR_C2S, key4, sizeof(key4)) == 0x34536e76U);
  CHECK(tutu_xor_key_start(0x1234, 0, TUTU_XOR_DIR_S2C, key4, sizeof(key4)) == 0x8b6ca898U);
  CHECK(tutu_xor_key_start(0x1234, 100, TUTU_XOR_DIR_C2S, key4, sizeof(key4)) == 0x66591837U);
  CHECK(tutu_xor_key_start(0x1234, 100, TUTU_XOR_DIR_S2C, key4, sizeof(key4)) == 0x556f5e5bU);
  CHECK(tutu_xor_key_start(0x0001, 1400, TUTU_XOR_DIR_C2S, key4, sizeof(key4)) == 0x0309697dU);
  CHECK(tutu_xor_key_start(0x1234, 100, TUTU_XOR_DIR_C2S, key1, sizeof(key1)) == 0x944a2bc2U);
  CHECK(tutu_xor_key_start(0x1234, 100, TUTU_XOR_DIR_S2C, key1, sizeof(key1)) == 0x20dbc0deU);
  CHECK(tutu_xor_key_start(0x1234, 1400, TUTU_XOR_DIR_C2S, key3, sizeof(key3)) == 0x5206d223U);
  CHECK(tutu_xor_key_start(0x1234, 1400, TUTU_XOR_DIR_S2C, key3, sizeof(key3)) == 0x1a8005feU);

  /* Payload XOR including key wrap-around and non-zero offset. */
  check_payload(input, key3, sizeof(key3), 0, "deacbcdda9bbd8aab6d7a7");
  check_payload(input, key3, sizeof(key3), 1, "adbfdcaebadbabb9d6a4b4");
  check_payload(input, key1, sizeof(key1), 7, "aaaba8a9aeafacada2a3a0");
  {
    uint8_t roundtrip[sizeof(input)];
    memcpy(roundtrip, input, sizeof(input));
    uint32_t start = tutu_xor_key_start(0x1234, sizeof(input), TUTU_XOR_DIR_C2S, key4, sizeof(key4));
    tutu_xor_payload(roundtrip, sizeof(roundtrip), key4, sizeof(key4), start);
    tutu_xor_payload(roundtrip, sizeof(roundtrip), key4, sizeof(key4), start);
    CHECK(memcmp(roundtrip, input, sizeof(input)) == 0);
  }

  if (failures) {
    fprintf(stderr, "%d failure(s)\n", failures);
    return 1;
  }

  puts("ok");
  return 0;
}
