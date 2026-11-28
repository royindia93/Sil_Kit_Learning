// =============================================================================
// sim_gateway / platforms/PlatformFactory.h
//
// The ONLY place that names concrete simulation platforms (twin of connectors/ConnectorFactory.h).
// A component parameter such as p_Simulation_Platform = "VEOS" picks one at init time.
// Adding Silver later = one class + one line here.
// =============================================================================
#pragma once
#include <memory>
#include <string>
#include "SynopsysPlatform.h"
#include "VeosPlatform.h"

inline std::unique_ptr<ISimulationPlatform> makeSimulationPlatform(const std::string& name)
{
    if (name == "VEOS")     return std::make_unique<cVeosPlatform>();
    if (name == "SYNOPSYS") return std::make_unique<cSynopsysPlatform>();
    return nullptr;   // unknown platform: the caller logs it and init fails
}
