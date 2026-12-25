#pragma once

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef TUTU_XOR_KEY_MAX
#define TUTU_XOR_KEY_MAX 64
#endif

/* Keep in sync with tutu_xor_key_start()/xor_with_key() in kmod/tutu.c. */
enum tutu_xor_dir {
  TUTU_XOR_DIR_C2S = 0,
  TUTU_XOR_DIR_S2C = 1,
};

static inline int tutu_xor_hexval(int c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

static inline int tutu_xor_parse_hex(const char *s, uint8_t *key, uint8_t *key_len, size_t max_len) {
  size_t len;

  if (!s || !key || !key_len)
    return -EINVAL;

  len = strlen(s);
  if (len == 0 || (len & 1))
    return -EINVAL;

  len /= 2;
  if (len > max_len || len > 255)
    return -E2BIG;

  memset(key, 0, max_len);
  for (size_t i = 0; i < len; i++) {
    int hi = tutu_xor_hexval((unsigned char) s[i * 2]);
    int lo = tutu_xor_hexval((unsigned char) s[i * 2 + 1]);

    if (hi < 0 || lo < 0)
      return -EINVAL;

    key[i] = (unsigned char) ((hi << 4) | lo);
  }

  *key_len = (uint8_t) len;
  return 0;
}

static inline uint32_t tutu_xor_mix32(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dU;
  x ^= x >> 15;
  x *= 0x846ca68bU;
  x ^= x >> 16;
  return x;
}

static inline uint32_t tutu_xor_key_start(uint16_t seq_host, uint32_t payload_len, enum tutu_xor_dir dir, const uint8_t *key,
                                          uint32_t key_len) {
  uint32_t base = 0;
  uint32_t salt;

  if (key_len >= 4)
    base = (uint32_t) key[0] | ((uint32_t) key[1] << 8) | ((uint32_t) key[2] << 16) | ((uint32_t) key[3] << 24);
  else if (key_len > 0)
    base = (uint32_t) key[0] * 0x01010101U;

  salt = base ^ (dir == TUTU_XOR_DIR_C2S ? 0x9e3779b9U : 0x7f4a7c15U);
  return tutu_xor_mix32((uint32_t) seq_host ^ salt ^ tutu_xor_mix32(payload_len));
}

static inline void tutu_xor_payload(uint8_t *p, uint32_t len, const uint8_t *key, uint32_t key_len, uint32_t key_start) {
  uint32_t offset  = 0;
  uint32_t key_off;

  if (!p || !key || !key_len || !len)
    return;

  key_off = key_start % key_len;
  while (offset < len) {
    uint32_t chunk = key_len - key_off;
    if (chunk > len - offset)
      chunk = len - offset;

    for (uint32_t i = 0; i < chunk; i++)
      p[offset + i] ^= key[key_off + i];

    offset += chunk;
    key_off = 0;
  }
}
