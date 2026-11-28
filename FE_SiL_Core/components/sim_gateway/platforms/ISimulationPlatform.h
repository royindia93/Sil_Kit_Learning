// =============================================================================
// sim_gateway / platforms/ISimulationPlatform.h
// The contract every simulation platform fills in (design doc section 8.5).
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "BusFrame.h"   // core/interfaces: sBusFrame, eBusType

// Uses the SAME neutral frame as the components (core/interfaces/BusFrame.h), so a frame
// from a simulator and a frame from SIL Kit look identical to everyone above.
enum class eTimeAuthority { SilKit, Simulator };   // who decides when time moves on

struct sSignalSample { std::string name; double value = 0.0; uint64_t timestamp_ns = 0; };

class ISimulationPlatform {
public:
    virtual ~ISimulationPlatform() = default;
    virtual bool connect(const std::string& configFile) = 0;
    virtual void disconnect() = 0;
    virtual eTimeAuthority timeAuthority() const = 0;
    virtual bool step(uint64_t now_ns, uint64_t dt_ns) = 0;
    virtual bool readFrames(std::vector<sBusFrame>& out) = 0;
    virtual bool writeFrame(const sBusFrame& frame) = 0;
    virtual bool readSignals(std::vector<sSignalSample>& out) = 0;
    virtual bool writeSignal(const sSignalSample& sample) = 0;
};
