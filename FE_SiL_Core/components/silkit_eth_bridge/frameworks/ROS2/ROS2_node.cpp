// =============================================================================
// silkit_eth_bridge / frameworks/ROS2/ROS2_node.cpp
// =============================================================================
#include "ROS2_node.h"

#include <algorithm>

cROSnode::cROSnode()
{
    param_event_handler_ = std::make_shared<rclcpp::ParameterEventHandler>(this);

    // 1. Parameters: each p_ becomes a ROS2 parameter with the same name.
    mapROS2parameterToParameter(p_activateInfoLogs, this);
    mapROS2parameterToParameter(p_RegistryUri, this);
    mapROS2parameterToParameter(p_EthNetworkName, this);
    mapROS2parameterToParameter(p_ParticipantConfig, this);
    mapROS2parameterToParameter(p_EtherTypeFilter, this);
    mapROS2parameterToParameter(p_VirtualTimeStep_us, this);
    mapROS2parameterToParameter(p_EnableCan, this);

    // 2. Inputs: i_EthFrame is fed by SIL Kit in framework_init(), so no ROS subscription here.

    // 3. Outputs: one ROS2 publisher, topic name = output name ("EthPayload").
    //    Same QoS as every other FE_SiL_Core node (KeepAll + reliable).
    //    (Your Core_ROS2.h also has createPublisherForCoreOutput<Node, CoreT, Msg>(node, output);
    //     use it instead if it returns the publisher.)
    publ_EthPayload = this->create_publisher<ros2_interfaces::msg::EthFrame>(o_EthPayload.name, getCoreQoS());

    // 4. Trigger: ROS2 service "Trigger_SilKit_Eth_Bridge" (std_srvs/Trigger).
    createServiceForCoreTrigger(this, t_trigger);
}

bool cROSnode::framework_init()
{
    // Join SIL Kit with the component name as participant name.
    std::string error;
    if (!m_silkit.connect(COMPONENT_NAME, p_RegistryUri.value, p_ParticipantConfig.value.path, error)) {
        log_error("Could not join SIL Kit at %s: %s", p_RegistryUri.value.c_str(), error.c_str());
        return false;                                   // init() fails, node stays Unconfigured
    }

    // Every Ethernet frame on the network goes into the component's input port.
    m_silkit.addEthernetReceiver("Eth_" + p_EthNetworkName.value, p_EthNetworkName.value,
        [this](uint64_t timestamp_ns, const uint8_t* data, size_t length) {
            sEthFrame frame;                            // ~1.5 KB, lives only during this call
            frame.timestamp_ns = timestamp_ns;
            frame.length = static_cast<uint32_t>(length);   // the component rejects lengths that are too big
            std::copy(data, data + std::min<size_t>(length, ETH_MAX_FRAME_BYTES), frame.bytes);
            i_EthFrame.receiveData(sizeof(frame), &frame, this);   // dropped unless the node is Active
        });

    // Optional: join SIL Kit virtual time, so frame timestamps are simulation time
    // and this node runs in lock-step with the other participants (design doc 6.6).
    if (p_VirtualTimeStep_us.value.value > 0) {
        m_silkit.enableVirtualTime(std::chrono::microseconds(p_VirtualTimeStep_us.value.value), nullptr);
    }

    // DUMMY: CAN path is reserved but not implemented yet.
    if (p_EnableCan.value) {
        log_warn("Enable_Can is true, but CAN receive is a dummy in this example and does nothing");
    }

    return m_silkit.start();
}

bool cROSnode::framework_deinit()
{
    m_silkit.stop();
    return true;
}

void cROSnode::provideEthPayloadFcn(uint64_t /*timestamp*/)
{
    const sEthPayload& p = o_EthPayload.data[0];

    ros2_interfaces::msg::EthFrame msg;
    // Simulation time from SIL Kit, not the wall clock (design doc 6.6, rule 1).
    msg.header.stamp.sec = static_cast<int32_t>(p.timestamp_ns / 1000000000ULL);
    msg.header.stamp.nanosec = static_cast<uint32_t>(p.timestamp_ns % 1000000000ULL);
    msg.header.frame_id = p_EthNetworkName.value;
    std::copy(p.dst_mac, p.dst_mac + 6, msg.dst_mac.begin());
    std::copy(p.src_mac, p.src_mac + 6, msg.src_mac.begin());
    msg.ether_type = p.ether_type;
    msg.vlan_id = p.vlan_id;
    msg.payload.assign(p.payload, p.payload + p.payload_length);

    publ_EthPayload->publish(msg);
}

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<cROSnode>();
    rclcpp::spin(node->get_node_base_interface());
    rclcpp::shutdown();
    return 0;
}
