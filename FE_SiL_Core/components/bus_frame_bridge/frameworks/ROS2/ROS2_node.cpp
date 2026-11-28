// =============================================================================
// bus_frame_bridge / frameworks/ROS2/ROS2_node.cpp
// =============================================================================
#include "ROS2_node.h"

cROSnode::cROSnode()
{
    param_event_handler_ = std::make_shared<rclcpp::ParameterEventHandler>(this);

    mapROS2parameterToParameter(p_activateInfoLogs, this);
    mapROS2parameterToParameter(p_RegistryUri, this);
    mapROS2parameterToParameter(p_ParticipantName, this);
    mapROS2parameterToParameter(p_Channels, this);
    mapROS2parameterToParameter(p_ParticipantConfig, this);
    mapROS2parameterToParameter(p_VirtualTimeStep_us, this);
    mapROS2parameterToParameter(p_IdFilter, this);

    publ_BusFrame = this->create_publisher<ros2_interfaces::msg::BusFrame>(o_BusFrame.name, getCoreQoS());
    createServiceForCoreTrigger(this, t_trigger);
}

bool cROSnode::framework_init()
{
    std::string error;
    if (!m_silkit.connect(p_ParticipantName.value, p_RegistryUri.value, p_ParticipantConfig.value.path, error)) {
        log_error("Could not join SIL Kit at %s: %s", p_RegistryUri.value.c_str(), error.c_str());
        return false;
    }

    // One connector per channel from the parameter, e.g. "ETHERNET:ETH1;CAN:CAN1".
    // Every connector delivers the same neutral sBusFrame, so ONE callback serves them all.
    auto toInput = [this](const sBusFrame& frame) {
        sBusFrame copy = frame;                                  // receiveData takes a non-const pointer
        i_BusFrame.receiveData(sizeof(copy), &copy, this);       // dropped unless Active
    };
    for (const auto& [type, network] : parseChannelList(p_Channels.value)) {
        if (!m_silkit.addChannel(type, network, toInput)) {
            log_error("Channel '%s' (%s) is not supported", network.c_str(), toString(type));
            return false;
        }
    }

    if (p_VirtualTimeStep_us.value.value > 0) {
        m_silkit.enableVirtualTime(std::chrono::microseconds(p_VirtualTimeStep_us.value.value), nullptr);
    }
    return m_silkit.start();
}

bool cROSnode::framework_deinit()
{
    m_silkit.stop();
    return true;
}

void cROSnode::provideBusFrameFcn(uint64_t /*timestamp*/)
{
    const sBusFrame& f = o_BusFrame.data[0];

    ros2_interfaces::msg::BusFrame msg;
    msg.header.stamp.sec = static_cast<int32_t>(f.timestamp_ns / 1000000000ULL);
    msg.header.stamp.nanosec = static_cast<uint32_t>(f.timestamp_ns % 1000000000ULL);
    msg.header.frame_id = f.channel;                 // "ETH1", "CAN1", "RadarObjects", ...
    msg.bus_type = toString(f.bus);                  // "ETHERNET", "CAN", "PUBSUB", ...
    msg.id = f.id;
    msg.flags = f.flags;
    msg.src_addr.assign(f.src_addr, f.src_addr + f.addr_len);
    msg.dst_addr.assign(f.dst_addr, f.dst_addr + f.addr_len);
    msg.payload.assign(f.payload, f.payload + f.payload_length);
    publ_BusFrame->publish(msg);
}

int main(int argc, char** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<cROSnode>();
    rclcpp::spin(node->get_node_base_interface());
    rclcpp::shutdown();
    return 0;
}
