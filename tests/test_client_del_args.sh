#!/usr/bin/env bash
set -euo pipefail

ktuctl_bin="${1:?usage: test_client_del_args.sh <ktuctl>}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

# client-del 缺少 address 或 uid 时，必须在连接内核模块之前就报错并打印 usage。
check_missing_args() {
  local rc=0
  "$ktuctl_bin" client-del "$@" >"$tmp/out" 2>"$tmp/err" || rc=$?

  if [ "$rc" -eq 0 ] || [ "$rc" -eq 134 ] || [ "$rc" -eq 139 ]; then
    echo "unexpected exit code $rc for: client-del $*" >&2
    cat "$tmp/err" >&2
    exit 1
  fi
  if ! grep -q "UID and address must be specified" "$tmp/err" ||
     grep -Eq "netlink|API mismatch" "$tmp/err"; then
    echo "wrong error path for: client-del $*" >&2
    cat "$tmp/err" >&2
    exit 1
  fi
}

check_missing_args
check_missing_args uid 105
check_missing_args address 127.0.0.1

echo "ok"
