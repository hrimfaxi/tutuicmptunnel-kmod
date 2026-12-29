#!/usr/bin/env bash
set -euo pipefail

ktuctl_bin="${1:?usage: test_client_del_args.sh <ktuctl>}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

# 这些字样只可能出现在已经连上内核模块/查询模式之后，缺参数时不应出现。
post_init_re='netlink|API mismatch|You must be in client mode|get_config_map'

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
     ! grep -q "Usage:" "$tmp/err" ||
     grep -Eq "$post_init_re" "$tmp/err"; then
    echo "wrong error path for: client-del $*" >&2
    cat "$tmp/err" >&2
    exit 1
  fi
}

# 关键字后缺参数值（如 client-del uid）直接走 usage，不必带参数不全的提示语。
check_usage_only() {
  local rc=0
  "$ktuctl_bin" client-del "$@" >"$tmp/out" 2>"$tmp/err" || rc=$?

  if [ "$rc" -eq 0 ] || [ "$rc" -eq 134 ] || [ "$rc" -eq 139 ]; then
    echo "unexpected exit code $rc for: client-del $*" >&2
    cat "$tmp/err" >&2
    exit 1
  fi
  if ! grep -q "Usage:" "$tmp/err" || grep -Eq "$post_init_re" "$tmp/err"; then
    echo "wrong error path for: client-del $*" >&2
    cat "$tmp/err" >&2
    exit 1
  fi
}

check_missing_args
check_missing_args uid 105
check_missing_args address 127.0.0.1
check_usage_only uid
check_usage_only address

echo "ok"
