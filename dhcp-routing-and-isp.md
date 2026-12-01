# From a DHCP lease to the internet

The examples below use the addresses from the Debian terminal session. Follow one packet through the setup to see how DHCP, the default gateway, the router, and the ISP work together.

### 1. DHCP configures the computer

**Dynamic Host Configuration Protocol (DHCP)** lets a newly connected device ask for network settings. In a home network, the router often runs the DHCP server. In a virtual machine, the virtualization software may provide the DHCP service.

| Setting | What Linux uses it for |
| --- | --- |
| IPv4 address | Identifies the interface when it sends and receives IPv4 packets. The example address is `10.0.2.15`. |
| Subnet mask | Defines the directly connected network. The mask `255.255.255.0` is written `/24`, so the example subnet is `10.0.2.0/24`. |
| Router | Supplies the gateway address, `10.0.2.2` in this example. Linux can use it to install a default route. |
| DNS servers | Give the system addresses of resolvers that can look up names such as `example.com`. |
| Lease time | Sets how long the client can use the assigned address. The client normally tries to renew the lease before it expires. |

A typical initial DHCPv4 lease uses four messages, remembered as **DORA**.

1. **Discover.** The client broadcasts a message to find DHCP servers. At this point it may have no usable IPv4 address.
2. **Offer.** A server proposes an address and configuration.
3. **Request.** The client requests the offered address and identifies the selected server.
4. **Acknowledge.** The server confirms the lease, and the client can apply the settings.

DHCPv4 uses UDP port 67 on the server and port 68 on the client. The initial broadcast works on the local link before the client has a default route. On a larger network, a DHCP relay can carry messages between the client and a server on another subnet.

[GeeksforGeeks · Dynamic Host Configuration Protocol (DHCP)](https://www.geeksforgeeks.org/computer-networks/dynamic-host-configuration-protocol-dhcp/)

### 2. Linux chooses a route

The command `ip -4 route show default` displays the IPv4 fallback route. Your output was:

```text
default via 10.0.2.2 dev enp0s3 proto dhcp src 10.0.2.15 metric 100
```

| Field | Meaning |
| --- | --- |
| `default` | The IPv4 route `0.0.0.0/0`. It matches any destination and is used when no more specific route matches in the selected routing table. |
| `via 10.0.2.2` | The next hop. Linux hands the packet to this gateway for forwarding. |
| `dev enp0s3` | The Ethernet interface Linux sends through. A VM can present a virtual Ethernet adapter under this name. |
| `proto dhcp` | The route was installed through DHCP. A ping using this route carries ICMP. |
| `src 10.0.2.15` | The source address Linux prefers when it selects one for traffic using this route. |
| `metric 100` | A routing preference. A lower metric is generally preferred among otherwise equivalent routes. |

A route to `10.0.2.0/24` is more specific than the default route. When you ping `10.0.2.2`, Linux uses the directly connected route, and the gateway itself is the destination. When you ping `8.8.8.8`, the default route can apply, and the gateway receives the packet on its way to that remote IP.

[GeeksforGeeks · Default Gateway in Networking](https://www.geeksforgeeks.org/computer-networks/default-gateway-in-networking/)

### 3. The router forwards the packet

A **router** forwards IP packets between networks. **Default gateway** describes the router's role from the sending computer's point of view. The word **gateway** also has a broader meaning in networking and can describe a system that connects or translates between different protocols.

For a ping to `8.8.8.8`, your machine builds an IPv4 packet addressed to `8.8.8.8` with source IP `10.0.2.15`. On the first Ethernet link, Linux wraps the packet in a frame addressed to the MAC address of `10.0.2.2`. It can use **ARP** to learn that MAC address. The gateway receives the frame, looks at the destination IP inside it, and uses its own routing table to decide where to forward the packet. Each routed Ethernet link can use different MAC addresses.

[GeeksforGeeks · Difference Between Router and Gateway](https://www.geeksforgeeks.org/computer-networks/difference-between-router-and-gateway/)

### 4. The ISP connects the local network to the internet

An **Internet Service Provider (ISP)** runs a network that gives customers internet access over technologies such as fiber, cable, DSL, mobile broadband, or satellite. On a typical home connection, the router sends internet-bound traffic upstream to the ISP. The ISP and other networks then forward it toward the destination. Two devices on the same home subnet can communicate locally even if the ISP connection is down.

A home router commonly uses **NAT** to let multiple devices with private IPv4 addresses share an upstream IPv4 address. For example, it can translate the source address on outgoing traffic and use the translation it recorded to deliver replies back to the correct device. In a VM using NAT, the guest's first gateway can be provided by the virtualization software, with the host's network connection carrying the traffic farther upstream.

```text
Linux guest       First gateway     Upstream networks         Destination
10.0.2.15  -----> 10.0.2.2    -----> host / router / ISP ... -> 8.8.8.8
```

[GeeksforGeeks · Internet Service Provider (ISP)](https://www.geeksforgeeks.org/computer-networks/isp-full-form/)

### Practice on Debian

| Command | What you can learn |
| --- | --- |
| `ip -br addr show dev enp0s3` | Identify the interface and distinguish its IPv4 address from its IPv6 addresses. |
| `ip -4 route show` | Find both the directly connected subnet and the default route. |
| `ip -4 route get 10.0.2.2` | See how Linux would reach a directly connected destination. Expect `dev enp0s3` without a `via` field in this setup. |
| `ip -4 route get 8.8.8.8` | Look up the next hop without sending a packet. Expect `via 10.0.2.2` if the default route applies. |
| `ip neigh show dev enp0s3` | Inspect entries Linux has learned for local neighbors, including their MAC addresses when available. |
| `ping -c 4 127.0.0.1` | Test IPv4 loopback inside the machine. |
| `ping -c 4 10.0.2.2` | Ask the gateway itself for an ICMP Echo Reply and observe round-trip time and packet loss. |
| `ip -6 route show default` | Check separately for an IPv6 default route. |

Compare the two `ip route get` outputs before running a ping. Identify the destination you asked for, the outgoing interface, the preferred source IP, and the next hop if there is one. A successful ping confirms an ICMP round trip at the time of the test. To check whether a website works, test the web service itself.
