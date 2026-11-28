// Compile checks for the dummies and the factory.
#include <type_traits>
#include "PlatformFactory.h"
#include "SilKit_Endpoint.h"
static_assert(!std::is_abstract_v<cSynopsysPlatform>, "cSynopsysPlatform must implement every ISimulationPlatform function");
static_assert(!std::is_abstract_v<cEthernetConnector> && !std::is_abstract_v<cCanConnector> && !std::is_abstract_v<cPubSubConnector>, "connectors must be complete");
bool stubs_check_lin_not_yet() { return makeConnector(eBusType::Lin) == nullptr; }   // LIN: no connector yet

static_assert(!std::is_abstract_v<cVeosPlatform>, "cVeosPlatform must implement every ISimulationPlatform function");
bool stubs_check_platforms() { return makeSimulationPlatform("VEOS") && makeSimulationPlatform("SYNOPSYS") && !makeSimulationPlatform("SILVER"); }
