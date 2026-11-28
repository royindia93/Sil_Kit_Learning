// =============================================================================
// core/frameworks/SILKIT/connectors/EthernetConnector.h
//
// Everything that is "Ethernet" lives here now (it used to be in the component):
//   byte 0..5 destination MAC, 6..11 source MAC, 12..13 EtherType,
//   EtherType 0x8100 = VLAN tag (2 more bytes, then the real EtherType), then the payload.
// =============================================================================
#pragma once

#include <algorithm>
#include "IBusConnector.h"
#include "silkit/services/ethernet/all.hpp"

class cEthernetConnector : public IBusConnector {
public:
    eBusType busType() const override { return eBusType::Ethernet; }

    bool attach(SilKit::IParticipant& participant, const std::string& network, FrameHandler onFrame) override
    {
        using namespace SilKit::Services::Ethernet;
        m_eth = participant.CreateEthernetController("Eth_" + network, network);
        m_eth->AddFrameHandler([network, onFrame](IEthernetController*, const EthernetFrameEvent& ev) {
            sBusFrame f;
            if (decode(ev.frame.raw.data(), ev.frame.raw.size(), f)) {   // malformed frames are skipped
                f.timestamp_ns = toSimTimeNs(ev.timestamp);
                setChannel(f, network);
                onFrame(f);
            }
        });
        return true;
    }

    void activate() override { if (m_eth) m_eth->Activate(); }

    // Raw Ethernet bytes -> neutral frame. Public and static so it can be unit-tested alone.
    static bool decode(const uint8_t* raw, size_t len, sBusFrame& out)
    {
        if (len < 14) return false;                                    // shorter than a header
        out.bus = eBusType::Ethernet;
        out.addr_len = 6;
        std::copy(raw + 0, raw + 6, out.dst_addr);
        std::copy(raw + 6, raw + 12, out.src_addr);
        size_t pos = 12;
        uint16_t type = static_cast<uint16_t>((raw[pos] << 8) | raw[pos + 1]);
        if (type == 0x8100 && len >= 18) {                              // VLAN tag
            out.flags = static_cast<uint32_t>(((raw[14] << 8) | raw[15]) & 0x0FFF);
            pos = 16;
            type = static_cast<uint16_t>((raw[pos] << 8) | raw[pos + 1]);
        }
        out.id = type;
        pos += 2;
        const size_t n = std::min<size_t>(len - pos, BUS_MAX_PAYLOAD_BYTES);
        out.payload_length = static_cast<uint32_t>(n);
        std::copy(raw + pos, raw + pos + n, out.payload);
        return true;
    }

private:
    SilKit::Services::Ethernet::IEthernetController* m_eth{nullptr};
};
