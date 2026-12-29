#pragma once

#include <linux/types.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define _STR(x) #x
#define STR(x)  _STR(x)

#define NELEMS(n) (sizeof(n) / sizeof(n[0]))

#define UID_LEN         256
#define UID_CONFIG_PATH "/etc/tutuicmptunnel/uids"

int ipv4_to_in6addr(__be32 ipv4, struct in6_addr *ip6);
int ipv6_ntop(char ipstr[INET6_ADDRSTRLEN], const struct in6_addr *ipv6);
int inaddr6_is_mapped_ipv4(const struct in6_addr *ipv6);

typedef struct uid_map_st {
  char *hostnames[UID_LEN];
} uid_map_t;

void uid_map_init(uid_map_t *map);
void uid_map_free(uid_map_t *map);
int  uid_map_load(uid_map_t *map, const char *filepath);
int  uid_map_get_host(const uid_map_t *map, int uid, const char **result_hostname);
int  uid_map_get_uid(const uid_map_t *map, const char *hostname, int *result_uid);

enum ktuctl_delete_status {
  KTUCTL_DELETE_NOT_FOUND = 0,
  KTUCTL_DELETE_PARTIAL,
  KTUCTL_DELETE_BOTH,
};

static inline enum ktuctl_delete_status ktuctl_classify_delete(bool found_egress, bool found_ingress) {
  if (found_egress && found_ingress)
    return KTUCTL_DELETE_BOTH;
  if (found_egress || found_ingress)
    return KTUCTL_DELETE_PARTIAL;
  return KTUCTL_DELETE_NOT_FOUND;
}

static inline bool ktuctl_server_add_clears_xor(bool xor_specified, bool had_old, uint8_t old_xor_key_len) {
  return !xor_specified && had_old && old_xor_key_len > 0;
}

/* Exact version match between userspace and kernel module, like NVIDIA's API check. */
static inline bool ktuctl_version_matches(const char *expected, const char *kmod_version) {
  if (!expected || !kmod_version)
    return false;
  return strcmp(expected, kmod_version) == 0;
}

/* Format `now` for the dump header. Never dereferences a failed localtime_r(). */
static inline char *ktuctl_format_local_time(char *buf, size_t len, time_t now) {
  struct tm tm_buf;

  if (!localtime_r(&now, &tm_buf) || !strftime(buf, len, "%F %T %Z", &tm_buf))
    snprintf(buf, len, "unknown time");
  return buf;
}

// vim: set sw=2 ts=2 expandtab:
