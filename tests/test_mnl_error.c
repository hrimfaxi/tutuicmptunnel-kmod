#include <errno.h>
#include <libmnl/libmnl.h>
#include <linux/netlink.h>
#include <stdio.h>
#include <string.h>

#include "netlink_util.h"

static int failures;

#define CHECK(cond)                                                                                                            \
  do {                                                                                                                         \
    if (!(cond)) {                                                                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                          \
      failures++;                                                                                                              \
    }                                                                                                                          \
  } while (0)

static int fail_cb(const struct nlmsghdr *nlh, void *data) {
  (void) nlh;
  (void) data;
  return MNL_CB_ERROR;
}

int main(void) {
  char             buf[MNL_SOCKET_BUFFER_SIZE];
  struct nlmsghdr *nlh;
  struct nlmsgerr *nlerr;
  int              rc;

  /* Kernel error: mnl_cb_run() returns -1 and sets errno from nlmsgerr.error. */
  memset(buf, 0, sizeof(buf));
  nlh              = mnl_nlmsg_put_header(buf);
  nlh->nlmsg_type  = NLMSG_ERROR;
  nlh->nlmsg_seq   = 42;
  nlh->nlmsg_flags = 0;
  nlerr            = mnl_nlmsg_put_extra_header(nlh, sizeof(*nlerr));
  memset(nlerr, 0, sizeof(*nlerr));
  nlerr->error = -EEXIST;

  errno = 0;
  rc    = mnl_cb_run_errno(buf, nlh->nlmsg_len, 42, 0, NULL, NULL);
  CHECK(rc == -EEXIST);

  /* Callback error: mnl_cb_run() returns -1 without touching errno. */
  memset(buf, 0, sizeof(buf));
  nlh              = mnl_nlmsg_put_header(buf);
  nlh->nlmsg_type  = 16;
  nlh->nlmsg_seq   = 42;
  nlh->nlmsg_flags = 0;

  errno = EAGAIN;
  rc    = mnl_cb_run_errno(buf, nlh->nlmsg_len, 42, 0, fail_cb, NULL);
  CHECK(rc == -EIO);

  if (failures) {
    fprintf(stderr, "%d failure(s)\n", failures);
    return 1;
  }

  puts("ok");
  return 0;
}
