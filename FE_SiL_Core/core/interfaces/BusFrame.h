// =============================================================================
// core/interfaces/BusFrame.h
//
// ONE neutral shape for "a frame from some bus". Every bus connector (Ethernet, CAN, later
// LIN/FlexRay) converts its own format INTO this struct, so components never see
// Ethernet headers, CAN flags or SIL Kit types.
//
// It has no SIL Kit, ROS2 or ADTF include: any layer may use it.
// =============================================================================
#pragma once

#include <cstdint>
#include <cstring>
#include <string>

// PubSub = a SIL Kit Pub/Sub topic (e.g. radar or camera object lists). 'channel' holds the topic name.
enum class eBusType : uint8_t { Unknown = 0, Ethernet = 1, Can = 2, Lin = 3, FlexRay = 4, PubSub = 5 };
constexpr uint8_t BUS_TYPE_COUNT = 6;

constexpr uint32_t BUS_MAX_PAYLOAD_BYTES = 1522;   // big enough for any Ethernet or CAN XL payload
constexpr uint32_t BUS_CHANNEL_NAME_BYTES = 32;   // also holds Pub/Sub topic names

// Fixed size (no pointers inside), so FE_SiL_Core ports can copy it safely.
struct sBusFrame {
    uint64_t timestamp_ns = 0;                      // simulation time (0 = unknown)
    eBusType bus = eBusType::Unknown;               // which kind of bus it came from
    char     channel[BUS_CHANNEL_NAME_BYTES] = {};  // network name, e.g. "ETH1" or "CAN1"
    uint32_t id = 0;                                // Ethernet: EtherType.  CAN: CAN identifier.  PubSub: 0.
    uint32_t flags = 0;                             // Ethernet: VLAN id (0 = none).  CAN: frame flags.  PubSub: 1 = truncated.
    uint8_t  src_addr[8] = {};                      // Ethernet: source MAC.  CAN: unused.
    uint8_t  dst_addr[8] = {};                      // Ethernet: destination MAC.  CAN: unused.
    uint8_t  addr_len = 0;                          // 6 for Ethernet, 0 for CAN
    uint32_t payload_length = 0;                    // valid bytes in 'payload'
    uint8_t  payload[BUS_MAX_PAYLOAD_BYTES] = {};   // the user data only, no bus header
};

inline const char* toString(eBusType t)
{
    switch (t) {
    case eBusType::Ethernet: return "ETHERNET";
    case eBusType::Can:      return "CAN";
    case eBusType::Lin:      return "LIN";
    case eBusType::FlexRay:  return "FLEXRAY";
    case eBusType::PubSub:   return "PUBSUB";
    default:                 return "UNKNOWN";
    }
}

inline eBusType busTypeFromString(const std::string& s)
{
    if (s == "ETHERNET" || s == "ETH") return eBusType::Ethernet;
    if (s == "CAN")                    return eBusType::Can;
    if (s == "LIN")                    return eBusType::Lin;
    if (s == "FLEXRAY")                return eBusType::FlexRay;
    if (s == "PUBSUB")                 return eBusType::PubSub;
    return eBusType::Unknown;
}

inline void setChannel(sBusFrame& f, const std::string& name)
{
    std::memset(f.channel, 0, sizeof(f.channel));
    std::strncpy(f.channel, name.c_str(), sizeof(f.channel) - 1);   // always leaves a closing zero
}
