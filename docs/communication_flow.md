# tutuicmptunnel-kmod Communication Flow

[English](./communication_flow.md) | [简体中文](./communication_flow_zh-CN.md)

This document describes the data-plane flow of the current implementation: how a UDP packet becomes ICMP through the tunnel, and how the response becomes UDP again.

## 1. Core Data Structures

### Server

- `user_map[uid]`: static configuration for each UID (read-only during ingress)
  - `address`: allowed client source IP (stored as IPv6; IPv4 uses the v4-mapped form)
  - `dport`: local target UDP service port on the server
  - `xor_key` / `xor_key_len`: optional XOR obfuscation key
  - `comment`: free-form note
  - `icmp_id`: kept for netlink layout and tool interface compatibility; **not used by the data path**
- `session_map[(address, sport, dport)]`: one entry per active session
  - key:
    - `address`: client address
    - `sport`: the `icmp_id` actually used by this flow (possibly rewritten by NAT to X)
    - `dport`: target UDP port on the server
  - value:
    - `uid`: owning user
    - `age`: last activity time (used for expiration)
    - `client_sport`: original client UDP source port from `icmp_seq` (P)
- `session_map` is periodically cleaned by kernel GC; egress deletes and drops a packet when its matched entry is expired.

### Client

- `egress_peer_map[(server_ip, server_udp_port)]`: outbound rule → `{uid, xor_key}`
- `ingress_peer_map[(server_ip, uid)]`: inbound rule → `{server_udp_port, xor_key}`

## 2. A Full Round Trip

Assume:

- The client application sends from local UDP source port `P` to server `S:9000`;
- The target service on the server listens on UDP `9000`;
- An intermediate NAT rewrites the client `icmp_id` from `P` to `X` and usually leaves `icmp_seq` unchanged (still `P`).

### Step 1: Client sends UDP → ICMP Echo Request

**Client egress (UDP → ICMP)**

1. Look up `(S, 9000)` in `egress_peer_map` to get `uid`.
2. Replace the 8-byte UDP header in place with a new ICMP Echo Request header:
   - IPv4 uses `Echo Request (8)`; IPv6 uses `ICMPv6 Echo Request (128)`
   - `code = uid`
   - `icmp_id = udp->source = P`
   - `icmp_seq = udp->source = P`
3. Change the IP protocol field to ICMP / ICMPv6 (and update the IPv4 header checksum).
4. Recompute the ICMP checksum (or let TX checksum offload do it).
5. If an XOR key is configured, XOR-obfuscate the payload.

After NAT, the server sees:

- source IP: client public IP
- `icmp_id = X`
- `icmp_seq = P` (normally unchanged)

### Step 2: Server receives ICMP → forwards to local UDP service

**Server ingress (ICMP → UDP)**

1. Validate:
   - IP version matches the L4 protocol (IPv4 must be ICMP, IPv6 must be ICMPv6)
   - `type = Echo Request`
   - `code = uid` and `user_map[uid]` exists
   - source IP equals `user->address`
2. Write a session entry using this packet's `icmp_id = X` and `icmp_seq = P`:
   - `session_key = (address, sport = X, dport = user->dport)`
   - `session_value = { uid, age = now, client_sport = P }`
   - **does not touch `user_map`'s `icmp_id`**
3. Rebuild the UDP header:
   - source port = this packet's `icmp_id = X` (the NAT-visible identifier, used as the reply destination port)
   - destination port = `user->dport = 9000`
   - length = `8 + payload_len`
4. If XOR is enabled, de-obfuscate the payload.
5. Compute the UDP checksum (if it folds to zero, write `0xffff` per RFC 768), reset the skb checksum state, then deliver it to the local UDP stack for validation.

The local UDP service sees a UDP packet from "client public IP:X".

### Step 3: Local service replies → ICMP Echo Reply

The local service sends its reply from UDP `9000` to "client public IP:X".

**Server egress (UDP → ICMP)**

1. Build the lookup key from the reply:
   - `address = ipv4/ipv6 daddr` (client public IP)
   - `sport = udp->dest = X`
   - `dport = udp->source = 9000`
   and look it up in `session_map`.
2. If no entry matches: treat it as unrelated UDP and accept unchanged (`NF_ACCEPT`).
3. If matched, validate:
   - `check_age()`: expired entry is deleted and the packet is dropped (`NF_DROP`)
   - `user_map[uid]`: missing/deleted user causes `NF_DROP`
4. Build the ICMP Echo Reply:
   - IPv4 `Echo Reply (0)` / IPv6 `ICMPv6 Echo Reply (129)`
   - `code = uid`
   - **`icmp_id = session's sport = X`** (this session's own id)
   - **`icmp_seq = session's client_sport = P`**
5. Overwrite the L4 header, change protocol, recompute the ICMP checksum; apply XOR if configured.
6. Send to the client public IP.

### Step 4: Client receives ICMP → restores UDP

**Client ingress (ICMP → UDP)**

1. Validate `type = Echo Reply`.
2. Look up `(source address = server IP, code = uid)` in `ingress_peer_map` to get `server_udp_port`.
   - Client ingress **does not use `icmp_id`**; it matches only on `code` (UID) and source address.
3. Rebuild the UDP header:
   - source port = `server_udp_port` from `ingress_peer_map` (server-side peer port)
   - **destination port = `icmp_seq = P`** (the original client source port)
4. If XOR is enabled, de-obfuscate the payload.
5. Compute the UDP checksum and reset the skb checksum state, then deliver to the local UDP stack.
6. Deliver to the application socket bound to local port `P`.

## 3. Field Mapping

| Stage | ICMP field | Meaning |
| ---- | ---- | ---- |
| Client egress | `code = uid` | Server `user_map` lookup key |
| Client egress | `icmp_id = P` | Local UDP source port (NAT may rewrite to X) |
| Client egress | `icmp_seq = P` | Original UDP source port (NAT normally leaves it) |
| Server ingress | `icmp_id = X` | Stored in `session_key.sport`; rebuilt UDP source port |
| Server ingress | `icmp_seq = P` | Stored in `session_value.client_sport` |
| Server egress | `icmp_id = session.sport (X)` | Fills back this session's NAT-visible id |
| Server egress | `icmp_seq = session.client_sport (P)` | Fills back the original client UDP source port |
| Client ingress | `code = uid` | Looks up `ingress_peer_map` |
| Client ingress | `icmp_seq = P` | Rebuilt UDP destination port (local application port) |

## 4. Boundaries and Constraints

- **Multiple UDP source ports on one client host**: one UID can be shared. Each flow has its own entry in `session_map` keyed by its `sport`; replies carry each flow's own id; client ingress restores the local port via `seq`.
- **Multiple client devices**: as documented in the WireGuard guide, assign a unique UID per device, because `user_map` stores one address/port/XOR/comment configuration per UID.
- **UID 0**: avoid UID 0. Ordinary ICMP Echo Reply packets also use code 0, so a UID-0 client matches normal ping replies from the server and converts them into UDP; use 1 ~ 255 instead.
- **NAT rewrites `icmp_id`**: does not affect correctness; the server records the id it sees and uses the same id in replies.
- **UDP source port 0 / ICMP `seq=0`**: treated as unused/reserved; ingress still rejects `seq == 0` and `ktuctl` port parsing rejects 0.
- **IPv4 UDP checksum=0**: legal ("no checksum") and allowed by egress; IPv6 still requires a nonzero checksum.
- **XOR**: both sides must configure the same key; it is only obfuscation, not encryption or authentication.
- **Large packets/fragmentation, GSO**: not fully supported yet; packets may be dropped or fail on certain paths. See the audit report for details.
- **kmod and ktuctl versions**: they share netlink structs (e.g., `tutu_stats`) and must be built/reloaded together on the same host; the ICMP data-plane wire format between server and client stays compatible, so each side can be upgraded independently.
