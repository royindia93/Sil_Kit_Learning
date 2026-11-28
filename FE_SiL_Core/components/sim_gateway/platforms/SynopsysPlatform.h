// =============================================================================
// sim_gateway / platforms/SynopsysPlatform.h      ***  DUMMY  ***
//
// Shows where a Synopsys simulator would plug in. Every function fails politely,
// so selecting "SYNOPSYS" today makes comp_init() return false with a clear log line.
// To make it real: fill in each function with the Synopsys tool's co-simulation API.
// Nothing else in FE_SiL_Core has to change (design doc section 9).
// =============================================================================
#pragma once
#include "ISimulationPlatform.h"

class cSynopsysPlatform : public ISimulationPlatform {
public:
    bool connect(const std::string& /*configFile*/) override { return false; }   // TODO: open the Synopsys session
    void disconnect() override {}
    eTimeAuthority timeAuthority() const override { return eTimeAuthority::SilKit; }
    bool step(uint64_t, uint64_t) override { return false; }                     // TODO: advance the model by dt
    bool readFrames(std::vector<sBusFrame>& out) override { out.clear(); return false; }
    bool writeFrame(const sBusFrame&) override { return false; }
    bool readSignals(std::vector<sSignalSample>& out) override { out.clear(); return false; }
    bool writeSignal(const sSignalSample&) override { return false; }
};
