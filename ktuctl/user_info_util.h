#pragma once

#include <net/if.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "list.h"
#include "tutuicmptunnel.h"

/*
 * Compare data-plane fields of a server user entry. Comment changes do not
 * affect active sessions; icmp_id is a compatibility field and is ignored.
 */
static inline bool tuctl_user_info_data_changed(const struct user_info *old_info, const struct user_info *new_info) {
  return memcmp(&old_info->address, &new_info->address, sizeof(old_info->address)) != 0 ||
         old_info->dport != new_info->dport || old_info->xor_key_len != new_info->xor_key_len ||
         memcmp(old_info->xor_key, new_info->xor_key, sizeof(old_info->xor_key)) != 0;
}

// vim: set sw=2 ts=2 expandtab:
