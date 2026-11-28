# One frame from any bus, in the neutral sBusFrame shape (core/interfaces/BusFrame.h).
# Add to your ros2_interfaces package: rosidl_generate_interfaces(... "msg/BusFrame.msg" DEPENDENCIES std_msgs)
std_msgs/Header header   # stamp = SIL Kit simulation time; frame_id = channel ("ETH1", "CAN1")
string bus_type          # "ETHERNET", "CAN", "LIN", "FLEXRAY", "PUBSUB"
uint32 id                # Ethernet: EtherType.  CAN: CAN identifier.
uint32 flags             # Ethernet: VLAN id.    CAN: frame flags.
uint8[] src_addr         # Ethernet: source MAC (6 bytes). CAN: empty.
uint8[] dst_addr         # Ethernet: destination MAC.      CAN: empty.
uint8[] payload          # user data only, no bus header
