// =============================================================================
// bus_frame_bridge / frameworks/ROS2/ROS2_node.h
// cComponent -> cCore_ROS -> cCore_Node -> cROSnode (this file), as in every FE_SiL_Core node.
// Its input comes from SIL Kit (any bus, through connectors); its output goes to ROS2.
// =============================================================================
#pragma once

#include "Core_ROS2.h"                         // your existing FE_SiL_Core header
#include "SilKit_Endpoint.h"                   // core/frameworks/SILKIT
#include "ros2_interfaces/msg/bus_frame.hpp"   // from ros2_interfaces/msg/BusFrame.msg

class cROSnode : public cCore_Node {
public:
    cROSnode();
    void provideBusFrameFcn(uint64_t timestamp) override;

protected:
    bool framework_init() override;
    bool framework_deinit() override;

private:
    std::shared_ptr<rclcpp::ParameterEventHandler> param_event_handler_;
    std::vector<rclcpp::ParameterCallbackHandle::SharedPtr> v_callbackHandles;
    rclcpp::Publisher<ros2_interfaces::msg::BusFrame>::SharedPtr publ_BusFrame;
    cSilKitEndpoint m_silkit;
};
