#!/usr/bin/env bash
set -euo pipefail

ktuctl="${1:?usage: test_ktuctl_ui.sh <ktuctl>}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

# Usage must no longer advertise obsolete icmp-id/sport options.
if "$ktuctl" server-add help >"$tmp/usage" 2>&1; then
  echo "server-add help unexpectedly succeeded" >&2
  exit 1
fi
if grep -q "icmp-id\|sport" "$tmp/usage"; then
  echo "obsolete keyword still advertised" >&2
  cat "$tmp/usage" >&2
  exit 1
fi

# Old scripts passing icmp-id must still parse it (ignored) and fail later on
# missing required arguments rather than unknown keyword.
if "$ktuctl" server-add icmp-id 42 >"$tmp/out" 2>"$tmp/err"; then
  echo "server-add with missing args unexpectedly succeeded" >&2
  exit 1
fi
grep -q "ignore obsolete icmp-id keyword" "$tmp/err"
grep -q "uid, address and port must be specified" "$tmp/err"

echo "ok"
