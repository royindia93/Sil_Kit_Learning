// =============================================================================
// core/frameworks/SILKIT/connectors/CanConnector.h
//
// Everything that is "CAN" lives here: CAN id, flags, DLC, data bytes.
// (In the first example CAN was a dummy. With the connector design it is ~40 lines.)
// =============================================================================
#pragma once

#include <algorithm>
#include "IBusConnector.h"
#include "silkit/services/can/all.hpp"

class cCanConnector : public IBusConnector {
public:
    eBusType busType() const override { return eBusType::Can; }

    bool attach(SilKit::IParticipant& participant, const std::string& network, FrameHandler onFrame) override
    {
        using namespace SilKit::Services::Can;
        m_can = participant.CreateCanController("Can_" + network, network);
        m_can->AddFrameHandler([network, onFrame](ICanController*, const CanFrameEvent& ev) {
            sBusFrame f;
            f.bus = eBusType::Can;
            f.timestamp_ns = toSimTimeNs(ev.timestamp);
            setChannel(f, network);
            f.id = ev.frame.canId;
            f.flags = ev.frame.flags;
            const size_t n = std::min<size_t>(ev.frame.dataField.size(), BUS_MAX_PAYLOAD_BYTES);
            f.payload_length = static_cast<uint32_t>(n);
            std::copy(ev.frame.dataField.begin(), ev.frame.dataField.begin() + n, f.payload);
            onFrame(f);
        });   // default: received frames only
        return true;
    }

    void activate() override
    {
        if (!m_can) return;
        m_can->SetBaudRate(500'000, 2'000'000, 0);   // 500 kbit/s classic, 2 Mbit/s FD (only used with a network simulator)
        m_can->Start();
    }

private:
    SilKit::Services::Can::ICanController* m_can{nullptr};
};
