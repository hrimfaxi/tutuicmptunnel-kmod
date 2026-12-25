#!/usr/bin/env bash
set -euo pipefail

script="${1:?usage: test_install_server_psk.sh <install-server.sh>}"

# Sourcing must not run main().
# shellcheck source=/dev/null
source "$script"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

# Build a PATH with od/tr only: no openssl, no xxd.
ln -s "$(command -v od)" "$tmp/od"
ln -s "$(command -v tr)" "$tmp/tr"

psk1="$(PATH="$tmp" generate_psk)"
psk2="$(PATH="$tmp" generate_psk)"

[[ ${#psk1} -eq 64 ]] || { echo "bad PSK length: ${#psk1}" >&2; exit 1; }
[[ "$psk1" =~ ^[0-9a-f]{64}$ ]] || { echo "bad PSK format: $psk1" >&2; exit 1; }
[[ "$psk1" != "$psk2" ]] || { echo "PSK is not random" >&2; exit 1; }

echo "ok"
