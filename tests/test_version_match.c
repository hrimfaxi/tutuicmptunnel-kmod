#include <assert.h>
#include <stdio.h>
#include <net/if.h>

#include "tuctl.h"
#include "list.h"
#include "tutuicmptunnel.h"

int main(void) {
  struct tutu_version kver = {};

  assert(ktuctl_version_matches("1.7", "1.7"));
  assert(!ktuctl_version_matches("1.7", "1.6"));
  assert(!ktuctl_version_matches("1.7", "1.7.1"));
  assert(!ktuctl_version_matches("1.7", "v1.7"));
  assert(!ktuctl_version_matches("1.7", "unknown"));
  assert(!ktuctl_version_matches("1.7", ""));
  assert(!ktuctl_version_matches(NULL, "1.7"));
  assert(!ktuctl_version_matches("1.7", NULL));

  snprintf(kver.version, sizeof(kver.version), "%s", "1.7");
  assert(ktuctl_version_matches(VERSION_STR, kver.version) == (strcmp(VERSION_STR, "1.7") == 0));
  assert(TUTU_CMD_GET_VERSION == TUTU_CMD_MAX);
  assert(TUTU_ATTR_VERSION == TUTU_ATTR_MAX);

  puts("test_version_match: OK");
  return 0;
}
