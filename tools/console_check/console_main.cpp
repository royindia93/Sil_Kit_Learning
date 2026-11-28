// =============================================================================
// tools/console_check  -  runs the REAL component.cpp and the SIL Kit connectors WITHOUT ROS2.
// cConsoleNode does what cROSnode does, but prints instead of publishing on ROS2.
//
// Usage:  console_check [registryUri] [channels] [idFilter] [seconds] [stepUs] [participantName]
//         defaults: silkit://localhost:8500  "ETHERNET:ETH1;CAN:CAN1"  0  10  1000  Bus_Frame_Bridge
// =============================================================================
#include <chrono>
#include <iostream>
#include <thread>

#include "SilKit_Endpoint.h"
#include "component.h"

class cConsoleNode : public cComponent {
public:
    void provideBusFrameFcn(uint64_t) override
    {
        const sBusFrame& f = o_BusFrame.data[0];
        std::cout << "[" << p_ParticipantName.value << "] t=" << f.timestamp_ns << " ns  " << toString(f.bus) << " " << f.channel
                  << "  id=0x" << std::hex << f.id << std::dec << "  flags=" << f.flags
                  << "  payload=" << f.payload_length << " bytes" << std::endl;
    }

protected:
    bool framework_init() override
    {
        std::string error;
        if (!m_silkit.connect(p_ParticipantName.value, p_RegistryUri.value, p_ParticipantConfig.value.path, error)) {
            log_error("Could not join SIL Kit: %s", error.c_str());
            return false;
        }
        auto toInput = [this](const sBusFrame& frame) { sBusFrame c = frame; i_BusFrame.receiveData(sizeof(c), &c, this); };
        for (const auto& [type, network] : parseChannelList(p_Channels.value)) {
            if (!m_silkit.addChannel(type, network, toInput)) {
                log_error("Channel '%s' (%s) is not supported", network.c_str(), toString(type));
                return false;
            }
        }
        if (p_VirtualTimeStep_us.value.value > 0)
            m_silkit.enableVirtualTime(std::chrono::microseconds(p_VirtualTimeStep_us.value.value), nullptr);
        return m_silkit.start();
    }
    bool framework_deinit() override { m_silkit.stop(); return true; }

private:
    void log_fw_error(std::string m) override { std::cerr << "ERROR " << m << std::endl; }
    void log_fw_warn(std::string m) override  { std::cout << "WARN  " << m << std::endl; }
    void log_fw_info(std::string m) override  { std::cout << "INFO  " << m << std::endl; }
    void log_fw_debug(std::string m) override { std::cout << "DEBUG " << m << std::endl; }
    cSilKitEndpoint m_silkit;
};

int main(int argc, char** argv)
{
    cConsoleNode node;
    node.p_activateInfoLogs.changeParameterValue(&node, false);
    if (argc > 1) node.p_RegistryUri.changeParameterValue(&node, argv[1]);
    if (argc > 2) node.p_Channels.changeParameterValue(&node, argv[2]);
    if (argc > 3) { auto f = node.p_IdFilter.value; f.value = std::stol(argv[3], nullptr, 0); node.p_IdFilter.changeParameterValue(&node, f); }
    const int seconds = argc > 4 ? std::stoi(argv[4]) : 10;
    if (argc > 6) node.p_ParticipantName.changeParameterValue(&node, std::string(argv[6]));
    if (argc > 5) { auto s = node.p_VirtualTimeStep_us.value; s.value = std::stol(argv[5]); node.p_VirtualTimeStep_us.changeParameterValue(&node, s); }

    if (!node.init())  { std::cerr << "init failed" << std::endl; return 1; }
    if (!node.start()) { std::cerr << "start failed" << std::endl; return 1; }
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
    (node.*(node.t_trigger.FcnPtr))();
    node.stop();
    node.deinit();
    if (node.framesOutOfOrder() > 0) return 3;
    return node.framesForwarded() > 0 ? 0 : 2;
}
