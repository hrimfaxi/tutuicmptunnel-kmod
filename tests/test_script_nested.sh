#!/usr/bin/env bash
set -euo pipefail

ktuctl="${1:?usage: test_script_nested.sh <ktuctl>}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

cat > "$tmp/outer.ktuctl" <<'EOF'
version
script /etc/hosts
version
EOF

if "$ktuctl" script "$tmp/outer.ktuctl" >"$tmp/out" 2>"$tmp/err"; then
  echo "nested script unexpectedly succeeded" >&2
  exit 1
fi

grep -q "nested 'script' command is not supported" "$tmp/err"
if [[ "$(grep -c 'https://github.com/hrimfaxi' "$tmp/out")" -ne 2 ]]; then
  echo "outer script did not continue after rejecting nested script" >&2
  cat "$tmp/out" >&2
  exit 1
fi

echo "ok"
