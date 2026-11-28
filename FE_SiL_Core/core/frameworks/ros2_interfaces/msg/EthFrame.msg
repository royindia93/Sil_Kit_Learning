# One Ethernet frame received from SIL Kit, taken apart into its fields.
# Add this file to your existing ros2_interfaces package and list it in
# rosidl_generate_interfaces(... "msg/EthFrame.msg" DEPENDENCIES std_msgs).
std_msgs/Header header   # stamp = SIL Kit simulation time; frame_id = SIL Kit network name
uint8[6] dst_mac
uint8[6] src_mac
uint16 ether_type        # 0x0800 IPv4, 0x86DD IPv6, 0x88B5 test data, ...
uint16 vlan_id           # 0 when not VLAN-tagged
uint8[] payload          # bytes after the Ethernet header
