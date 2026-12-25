[English](./README.md) | [简体中文](./README_zh-CN.md)

---

# tutuicmptunnel.ko

`tutuicmptunnel.ko` is the core kernel module of `tutuicmptunnel-kmod`.
The userspace tool `ktuctl` interacts with this module via **netlink** to create, update, view, and delete tunnel configurations.

## Module Parameters

### Loading Method

Unload the old module first, then reload it with parameters via `modprobe`:

```sh
rmmod tutuicmptunnel
modprobe tutuicmptunnel force_sw_checksum=1 allowed_uid=1000
```

### Runtime Parameters (Adjustable Dynamically)

| Parameter | Description | Default |
| ---- | ---- | ------ |
| `force_sw_checksum` | Force software checksum calculation. In some virtualization/cloud environments (e.g., certain Alibaba Cloud instances, QEMU's e1000e NIC), hardware checksum is unavailable or unreliable, and this must be set to `1` to send correct checksums. | `0` (disabled) |
| `allowed_uid` | UID of the user allowed to read or modify `tutuicmptunnel-kmod` configuration. `< 0` means disabled. | `-1` |
| `allowed_gid` | GID of the group allowed to read or modify `tutuicmptunnel-kmod` configuration. `< 0` means disabled. | `-1` |

### Load-Time Parameters (Only Effective at Module Load)

| Parameter | Description | Default |
| ---- | ---- | ------ |
| `egress_peer_map_size` | Size of the egress peer map, must be a power of two and no less than 256. | `1024` |
| `ingress_peer_map_size` | Size of the ingress peer map, must be a power of two and no less than 256. | `1024` |
| `session_map_size` | Size of the session map, must be a power of two and no less than 256. | `16384` |
| `local_only` | Client-only interception mode. When `1`, the egress hook is registered at `NF_INET_LOCAL_OUT`, so only locally generated UDP is intercepted; when `0`, it is registered at `NF_INET_POST_ROUTING`, so forwarded/routed UDP is intercepted as well (server mode). | `0` (disabled) |

> [!NOTE]
> Only `force_sw_checksum`, `allowed_uid`, and `allowed_gid` support dynamic runtime adjustment; the remaining parameters cannot be modified after the module is loaded and require reloading the module to change.

> [!WARNING]
> Do not use `UID 0`. Ordinary ICMP Echo Reply packets use `code` 0, so a UID-0 client also matches normal ping replies from the server. Use a UID in the range `1 ~ 255` instead.

## Runtime Adjustment Example

Modify runtime parameters directly via the sysfs interface:

```sh
# Enable software checksum
echo 1 > /sys/module/tutuicmptunnel/parameters/force_sw_checksum
```

## Fragmentation and GSO Handling

The tunnel rewrites UDP/ICMP headers in place and only handles non-fragmented, non-GSO packets:

- **IPv4 fragments**: a fragment matching a tunneled flow (i.e. the first fragment, which carries the L4 header) is dropped and counted in `fragmented`. Non-first fragments have no L4 header and are passed through untouched.
- **GSO packets**: ingress and egress drop packets with `skb_is_gso()` set and count them in `gso`.

As a result, UDP datagrams large enough to require IP fragmentation or GSO (typically larger than the path MTU) are not tunneled and are silently dropped. The counters are shown as `fragmented` and `GSO` in the `Packets:` section of `ktuctl status debug`. Keep tunneled datagrams within the path MTU to avoid these drops.

## Netlink Scope

All configuration, maps, and session state are global (not per network namespace). The generic netlink family is therefore restricted to the initial network namespace; operations from other network namespaces are rejected.

## Notes and Recommendations

> [!TIP]
> When encountering checksum issues with ICMP encapsulated packets in cloud/virtualization environments, it is recommended to first enable `force_sw_checksum` for verification:
>
> ```sh
> echo 1 > /sys/module/tutuicmptunnel/parameters/force_sw_checksum
> ```
