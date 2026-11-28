// =============================================================================
// core/frameworks/SILKIT/connectors/IBusConnector.h
//
// The contract for "one kind of SIL Kit controller". Each connector:
//   1. creates its SIL Kit controller on a network          (attach)
//   2. switches it on when communication is ready           (activate)
//   3. turns every received frame into a neutral sBusFrame  (inside its frame handler)
// The endpoint only talks to this interface, so it never needs to know Ethernet or CAN details.
// =============================================================================
#pragma once

#include <chrono>
#include <functional>
#include <string>

#include "BusFrame.h"                 // core/interfaces
#include "silkit/SilKit.hpp"

class IBusConnector {
public:
    using FrameHandler = std::function<void(const sBusFrame&)>;
    virtual ~IBusConnector() = default;

    virtual eBusType busType() const = 0;
    virtual bool attach(SilKit::IParticipant& participant, const std::string& network, FrameHandler onFrame) = 0;
    virtual void activate() = 0;

protected:
    // Without virtual time SIL Kit marks the time as unknown (negative or max). We use 0 then.
    static uint64_t toSimTimeNs(std::chrono::nanoseconds t)
    {
        const auto n = t.count();
        return (n >= 0 && n != std::chrono::nanoseconds::max().count()) ? static_cast<uint64_t>(n) : 0u;
    }
};
