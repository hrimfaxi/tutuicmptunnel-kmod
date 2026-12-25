#pragma once

#include <errno.h>
#include <stddef.h>

#include <libmnl/libmnl.h>

/*
 * mnl_cb_run() returns -1 both for kernel errors (errno is set from
 * nlmsgerr.error) and for callback errors (errno is not set). Return a
 * negative errno in both cases so callers never turn a failure into success
 * or pick up a stale errno.
 */
static inline int mnl_cb_run_errno(const void *buf, size_t numbytes, unsigned int seq, unsigned int portid, mnl_cb_t cb,
                                   void *data) {
  int rc, saved;

  errno = 0;
  rc    = mnl_cb_run(buf, numbytes, seq, portid, cb, data);
  saved = errno;
  if (rc >= 0)
    return rc;

  return saved ? -saved : -EIO;
}

// vim: set sw=2 ts=2 expandtab:
