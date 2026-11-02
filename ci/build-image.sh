#!/usr/bin/env bash
# 构建 CI 基础镜像。在 runner 宿主机（l114）上执行。
#
# 会构建：
#   ci:24.04              —— 闸门 job 用的轻量镜像（无内核头文件）
#   ci-kmod:<发行版>       —— 矩阵 job 用的镜像（含该发行版内核头文件）
#
# 用法:
#   ci/build-image.sh                                          # 只建本地镜像
#   REGISTRY=gitlab.zdxlz.com:5050/crypto/tutuicmptunnel-kmod ci/build-image.sh
#                                                              # 同时打到 registry 并推送
#   DISTROS="20.04 24.04" ci/build-image.sh                    # 只建指定发行版
#
# 注意：每个 kmod 镜像约 1~2 GB，5 个发行版需要 10 GB 左右（本地 + registry 各一份）。

set -euo pipefail

DISTROS=${DISTROS:-"20.04 22.04 24.04 26.04 latest"}
TAG_MAIN=${TAG_MAIN:-24.04}
REGISTRY=${REGISTRY:-}

cd "$(dirname "$0")/.."

# 每个镜像同时打本地 tag 和 registry tag，避免重复构建
tags_for() {
  local name=$1 tag=$2
  printf -- '-t %s:%s ' "$name" "$tag"
  if [ -n "$REGISTRY" ]; then
    printf -- '-t %s/%s:%s' "$REGISTRY" "$name" "$tag"
  fi
}

build() {
  local name=$1 tag=$2; shift 2
  # shellcheck disable=SC2046
  docker build -f ci/Dockerfile "$@" $(tags_for "$name" "$tag") .
  if [ -n "$REGISTRY" ]; then
    docker push "$REGISTRY/$name:$tag"
  fi
}

build ci "$TAG_MAIN"

for d in ${DISTROS}; do
  echo "=== ubuntu:${d} ==="
  build ci-kmod "$d" --build-arg "BASE_IMAGE=ubuntu:${d}" --build-arg WITH_KMOD_DEPS=1
done

echo "完成:"
docker images --format '  {{.Repository}}:{{.Tag}}  {{.Size}}' | grep -E 'tuci-ci|/ci(-kmod)?:' || true
