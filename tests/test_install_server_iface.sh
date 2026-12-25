#!/usr/bin/env bash
set -euo pipefail

script="${1:?usage: test_install_server_iface.sh <install-server.sh>}"

# Sourcing must not run main().
# shellcheck source=/dev/null
source "$script"

NET_IFACE=""

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/bin"
cat > "$tmp/bin/ip" <<'EOF'
#!/usr/bin/env bash
if [[ "$*" != "-o route show default" ]]; then
  echo "unexpected ip args: $*" >&2
  exit 1
fi
cat "$FAKE_ROUTE_FILE"
EOF
chmod +x "$tmp/bin/ip"

route_file="$tmp/route"
export FAKE_ROUTE_FILE="$route_file"

# Gateway default route: iface is field 5 after "via <gw> dev".
printf '%s\n' 'default via 192.168.1.1 dev enp4s0 proto dhcp src 192.168.1.2 metric 100' > "$route_file"
got="$(PATH="$tmp/bin:$PATH" detect_iface)"
[[ "$got" == "enp4s0" ]] || { echo "gateway route: expected enp4s0, got '$got'" >&2; exit 1; }

# On-link default route: no "via", iface follows "dev" directly.
printf '%s\n' 'default dev wg0 proto kernel scope link src 10.0.0.2' > "$route_file"
got="$(PATH="$tmp/bin:$PATH" detect_iface)"
[[ "$got" == "wg0" ]] || { echo "on-link route: expected wg0, got '$got'" >&2; exit 1; }

# Empty default route must fail with the documented hint.
: > "$route_file"
if got="$(PATH="$tmp/bin:$PATH" detect_iface 2>"$tmp/err")"; then
  echo "empty route unexpectedly succeeded: '$got'" >&2
  exit 1
fi
grep -q "Cannot auto-detect network interface" "$tmp/err"

echo "ok"
