// =============================================================================
// tools/console_check  -  runs the REAL component.cpp and SilKit_Endpoint.h WITHOUT ROS2.
//
// cConsoleNode does exactly what cROSnode does, except provideEthPayloadFcn() prints to
// the terminal instead of publishing on ROS2. Use it to test the SIL Kit side on a PC
// that has no ROS2. It is a test harness, not an FE_SiL_Core framework.
//
// Usage:  console_check [registryUri] [networkName] [etherTypeFilter] [seconds] [stepUs]
// =============================================================================
#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>

#include "component.h"
#include "SilKit_Endpoint.h"

class cConsoleNode : public cComponent {
public:
    void provideEthPayloadFcn(uint64_t) override
    {
        const sEthPayload& p = o_EthPayload.data[0];
        std::string text(reinterpret_cast<const char*>(p.payload), p.payload_length);
        text.erase(std::find(text.begin(), text.end(), '\0'), text.end());   // drop zero padding
        std::cout << "[out] t=" << p.timestamp_ns << " ns  EtherType=0x" << std::hex << p.ether_type << std::dec
                  << "  vlan=" << p.vlan_id << "  payload=" << p.payload_length << " bytes  \"" << text << "\""
                  << std::endl;
    }

protected:
    bool framework_init() override
    {
        std::string error;
        if (!m_silkit.connect(COMPONENT_NAME, p_RegistryUri.value, p_ParticipantConfig.value.path, error)) {
            log_error("Could not join SIL Kit: %s", error.c_str());
            return false;
        }
        m_silkit.addEthernetReceiver("Eth_" + p_EthNetworkName.value, p_EthNetworkName.value,
            [this](uint64_t ts, const uint8_t* data, size_t length) {
                sEthFrame frame;
                frame.timestamp_ns = ts;
                frame.length = static_cast<uint32_t>(length);
                std::copy(data, data + std::min<size_t>(length, ETH_MAX_FRAME_BYTES), frame.bytes);
                i_EthFrame.receiveData(sizeof(frame), &frame, this);
            });
        if (p_VirtualTimeStep_us.value.value > 0) {
            m_silkit.enableVirtualTime(std::chrono::microseconds(p_VirtualTimeStep_us.value.value), nullptr);
        }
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
    // Set parameters the same way the ROS2 parameter callbacks would.
    node.p_activateInfoLogs.changeParameterValue(&node, true);
    if (argc > 1) node.p_RegistryUri.changeParameterValue(&node, argv[1]);
    if (argc > 2) node.p_EthNetworkName.changeParameterValue(&node, argv[2]);
    if (argc > 3) { sIntegerParameter f = node.p_EtherTypeFilter.value; f.value = std::stol(argv[3], nullptr, 0);
                    node.p_EtherTypeFilter.changeParameterValue(&node, f); }
    const int seconds = argc > 4 ? std::stoi(argv[4]) : 10;
    if (argc > 5) { sIntegerParameter s = node.p_VirtualTimeStep_us.value; s.value = std::stol(argv[5]);
                    node.p_VirtualTimeStep_us.changeParameterValue(&node, s); }

    if (!node.init())  { std::cerr << "init failed" << std::endl; return 1; }   // like ROS2 on_configure
    if (!node.start()) { std::cerr << "start failed" << std::endl; return 1; }  // like ROS2 on_activate
    std::this_thread::sleep_for(std::chrono::seconds(seconds));
    (node.*(node.t_trigger.FcnPtr))();                                          // prints the counters
    node.stop();
    node.deinit();
    return node.framesForwarded() > 0 ? 0 : 2;
}
