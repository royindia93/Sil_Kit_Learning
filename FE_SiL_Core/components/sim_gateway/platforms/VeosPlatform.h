// =============================================================================
// sim_gateway / platforms/VeosPlatform.h      ***  DUMMY  ***
//
// Where dSPACE VEOS plugs in. To make it real, fill each function with the open-source
// VEOS CoSim client (github.com/dspace-group/veos-cosim-client, DsVeosCoSim):
//   connect -> DsVeosCoSim_Connect, step -> poll/advance, readFrames/writeFrame -> CAN/Eth calls.
// Every function fails politely today, so selecting "VEOS" makes init fail with a clear log line.
// =============================================================================
#pragma once
#include "ISimulationPlatform.h"

class cVeosPlatform : public ISimulationPlatform {
public:
    bool connect(const std::string& /*configFile*/) override { return false; }   // TODO: DsVeosCoSim_Connect
    void disconnect() override {}
    eTimeAuthority timeAuthority() const override { return eTimeAuthority::Simulator; }   // VEOS drives time
    bool step(uint64_t, uint64_t) override { return false; }
    bool readFrames(std::vector<sBusFrame>& out) override { out.clear(); return false; }
    bool writeFrame(const sBusFrame&) override { return false; }
    bool readSignals(std::vector<sSignalSample>& out) override { out.clear(); return false; }
    bool writeSignal(const sSignalSample&) override { return false; }
};
