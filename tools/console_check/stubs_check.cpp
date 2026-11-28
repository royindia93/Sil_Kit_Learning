// Compile checks for the dummies and the factory.
#include <type_traits>
#include "SynopsysBackend.h"
#include "SilKit_Endpoint.h"
static_assert(!std::is_abstract_v<cSynopsysBackend>, "cSynopsysBackend must implement every ISimulatorBackend function");
static_assert(!std::is_abstract_v<cEthernetBusAdapter> && !std::is_abstract_v<cCanBusAdapter>, "adapters must be complete");
bool stubs_check_lin_not_yet() { return makeBusAdapter(eBusType::Lin) == nullptr; }   // LIN: no adapter yet
