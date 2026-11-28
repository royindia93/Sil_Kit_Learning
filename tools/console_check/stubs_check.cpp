// Compile check for the dummy stubs: they must at least build and fill in the whole interface.
#include <type_traits>
#include "SynopsysBackend.h"
#include "SilKit_Endpoint.h"
static_assert(!std::is_abstract_v<cSynopsysBackend>, "cSynopsysBackend must implement every ISimulatorBackend function");
bool stubs_check_can_is_dummy()
{
    cSilKitEndpoint ep;   // not connected: the CAN dummy must simply say "no"
    return !ep.addCanReceiver("Can1", "CAN1", nullptr);
}
