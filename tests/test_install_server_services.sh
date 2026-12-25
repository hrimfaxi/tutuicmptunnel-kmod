#!/usr/bin/env bash
set -euo pipefail

script="${1:?usage: test_install_server_services.sh <install-server.sh> <repo_root>}"
repo_root="${2:?usage: test_install_server_services.sh <install-server.sh> <repo_root>}"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/bin"
cat > "$tmp/bin/systemctl" <<'EOF'
#!/usr/bin/env bash
exit 0
EOF
chmod +x "$tmp/bin/systemctl"

# Sourcing must not run main().
# shellcheck source=/dev/null
TUTU_INSTALL_DIR="$repo_root" TUTU_ETC_DIR="$tmp/etc" source "$script"

PATH="$tmp/bin:$PATH" install_services "supersecretpsk123" "eth0" >/dev/null

env_file="$tmp/etc/default/tutuicmptunnel-tuctl-server"
unit="$tmp/etc/systemd/system/tutuicmptunnel-tuctl-server.service"

[[ -f "$env_file" ]] || { echo "missing env file" >&2; exit 1; }
[[ "$(stat -c %a "$env_file")" == "600" ]] || { echo "env file mode is not 600" >&2; exit 1; }
grep -qx 'TUTUICMPTUNNEL_PSK=supersecretpsk123' "$env_file"

[[ -f "$unit" ]] || { echo "missing unit" >&2; exit 1; }
grep -qx "EnvironmentFile=-$env_file" "$unit"
grep -q 'ExecStart=/usr/local/bin/tuctl_server --psk=${TUTUICMPTUNNEL_PSK} ' "$unit"
if grep -q 'supersecretpsk123' "$unit"; then
  echo "PSK leaked into unit file" >&2
  exit 1
fi

# Default: do not override the Argon2 memory limit (64 MiB, same as clients).
if grep -q 'TUTUICMPTUNNEL_PWHASH_MEMLIMIT' "$unit"; then
  echo "default install must not override PWHASH_MEMLIMIT" >&2
  exit 1
fi

# Explicit override must be written into the unit and match summary expectations.
MEMLIMIT=1048576 PATH="$tmp/bin:$PATH" install_services "supersecretpsk123" "eth0" >/dev/null
grep -q '^Environment="TUTUICMPTUNNEL_PWHASH_MEMLIMIT=1048576"$' "$unit"
[[ "$(stat -c %a "$env_file")" == "600" ]]

echo "ok"
