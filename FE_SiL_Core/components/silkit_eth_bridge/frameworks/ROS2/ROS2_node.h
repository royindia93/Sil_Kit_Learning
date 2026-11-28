// =============================================================================
// silkit_eth_bridge / frameworks/ROS2/ROS2_node.h
//
// The ROS2 wrapper for this component, same pattern as every other FE_SiL_Core node:
//   cComponent (logic)  ->  cCore_ROS / cCore_Node (FE_SiL_Core ROS toolbox)  ->  cROSnode (this file)
//
// Special for this node: its INPUT does not come from a ROS topic but from SIL Kit.
// So it owns a cSilKitEndpoint (core/frameworks/SILKIT) and feeds i_EthFrame from it.
// Its OUTPUT goes to a normal ROS2 publisher.
// =============================================================================
#pragma once

#include "Core_ROS2.h"                         // cCore_ROS, cCore_Node (your existing FE_SiL_Core header)
#include "SilKit_Endpoint.h"                   // core/frameworks/SILKIT (new)
#include "ros2_interfaces/msg/eth_frame.hpp"   // generated from ros2_interfaces/msg/EthFrame.msg (new)

class cROSnode : public cCore_Node {           // class name must stay cROSnode
public:
    cROSnode();

    // Pure virtual in cComponent: publish o_EthPayload on ROS2.
    void provideEthPayloadFcn(uint64_t timestamp) override;

protected:
    // Called by cCore_StateMachine::init() / deinit() (ROS2 on_configure / on_cleanup).
    bool framework_init() override;    // joins SIL Kit and starts listening
    bool framework_deinit() override;  // leaves SIL Kit

private:
    std::shared_ptr<rclcpp::ParameterEventHandler> param_event_handler_;
    std::vector<rclcpp::ParameterCallbackHandle::SharedPtr> v_callbackHandles;

    // one publisher per output (FE_SiL_Core naming: publ_<Output>)
    rclcpp::Publisher<ros2_interfaces::msg::EthFrame>::SharedPtr publ_EthPayload;

    // our seat on the SIL Kit bus (replaces the usual subs_<Input> ROS subscription)
    cSilKitEndpoint m_silkit;
};
