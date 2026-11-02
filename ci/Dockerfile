# CI 基础镜像：apt 依赖烤进镜像，job 启动即可编译，不再每次 apt-get install。
#
# 构建（在 runner 宿主机，例如 l114）：
#   ci/build-image.sh                       # 构建闸门镜像 + 全发行版矩阵镜像
#   DISTROS="20.04 22.04" ci/build-image.sh # 只构建指定发行版
#
# 说明：
# - apt 走 USTC 镜像（http）：基础镜像没有 ca-certificates，https 会校验失败；
#   apt 用 GPG 校验 InRelease 签名，http 不影响完整性。
# - 20.04/22.04 用 /etc/apt/sources.list，24.04+ 用 deb822 的 ubuntu.sources，两者都处理。
# - WITH_KMOD_DEPS=1 额外装内核头文件（对应发行版自带版本）+ dwarves/libelf-dev（BTF 需要）。

# git-cliff 从 Docker Hub 的官方镜像里取，避免 job 运行时访问 GitHub
ARG GIT_CLIFF_IMAGE=orhunp/git-cliff:2.14.2
FROM ${GIT_CLIFF_IMAGE} AS gitcliff

ARG BASE_IMAGE=ubuntu:24.04
FROM ${BASE_IMAGE}

ARG UBUNTU_MIRROR=http://mirrors.ustc.edu.cn/ubuntu
ARG WITH_KMOD_DEPS=0

ENV DEBIAN_FRONTEND=noninteractive

COPY --from=gitcliff /usr/local/bin/git-cliff /usr/local/bin/git-cliff

RUN set -eux; \
    for f in /etc/apt/sources.list /etc/apt/sources.list.d/ubuntu.sources; do \
      if [ -f "$f" ]; then \
        sed -i -E "s#https?://(archive|security)\.ubuntu\.com/ubuntu/?#${UBUNTU_MIRROR}#g" "$f"; \
      fi; \
    done; \
    apt-get update -qq; \
    apt-get install -y --no-install-recommends \
      ca-certificates git \
      build-essential cmake pkg-config \
      libsodium-dev libmnl-dev flex bison \
      curl openssl; \
    if [ "$WITH_KMOD_DEPS" = "1" ]; then \
      apt-get install -y --no-install-recommends \
        linux-headers-generic kmod dwarves libelf-dev; \
    fi; \
    apt-get clean; \
    rm -rf /var/lib/apt/lists/*
