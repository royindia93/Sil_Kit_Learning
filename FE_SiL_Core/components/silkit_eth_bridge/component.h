// =============================================================================
// silkit_eth_bridge / component.h
//
// WHAT THIS COMPONENT DOES (plain words)
//   1. An Ethernet frame arrives from SIL Kit (sent by VEOS, CANoe, or the test sender).
//   2. The framework layer hands the raw bytes to this component on input  i_EthFrame.
//   3. processEthFrameInput() reads the Ethernet header (MAC addresses, EtherType),
//      optionally filters by EtherType, and copies the payload out.
//   4. The result goes out on output  o_EthPayload.  The framework layer (ROS2 here)
//      publishes it to the rest of the system.
//
// This file contains NO SIL Kit and NO ROS2 code. That is the FE_SiL_Core rule:
// the same component.h/.cpp builds for ROS2, ADTF or plain SIL Kit.
// =============================================================================
#pragma once

#include <cstdint>
#include <string>
#include "Core_Component.h"   // cCore_Component, sParameter, sInput, sOutput, sTrigger

// Required by FE_SiL_Core: becomes the ROS2 node name and the SIL Kit participant name.
#define COMPONENT_NAME "SilKit_Eth_Bridge"

// -----------------------------------------------------------------------------
// Data types that travel on the ports.
// Fixed-size structs (no pointers inside) so sInput/sOutput can copy them safely.
// -----------------------------------------------------------------------------
constexpr uint32_t ETH_MAX_FRAME_BYTES = 1522;   // largest normal Ethernet frame incl. one VLAN tag

// One raw Ethernet frame exactly as SIL Kit delivered it (no checksum at the end).
struct sEthFrame {
    uint64_t timestamp_ns = 0;                   // simulation time the frame was sent
    uint32_t length = 0;                         // how many bytes in 'bytes' are valid
    uint8_t  bytes[ETH_MAX_FRAME_BYTES] = {};    // the frame itself
};

// The same frame, taken apart into its fields.
struct sEthPayload {
    uint64_t timestamp_ns = 0;
    uint8_t  dst_mac[6] = {};                    // destination address
    uint8_t  src_mac[6] = {};                    // source address
    uint16_t ether_type = 0;                     // what kind of data is inside (e.g. 0x0800 = IPv4)
    uint16_t vlan_id = 0;                        // 0 when the frame has no VLAN tag
    uint32_t payload_length = 0;
    uint8_t  payload[ETH_MAX_FRAME_BYTES] = {};  // the data after the header
};

class cComponent : public cCore_Component {      // class name must stay cComponent
public:
    cComponent();
    virtual ~cComponent() = default;

    // ---- p_ parameters: set from the launch file (ROS2) or params.yaml (SIL Kit) ----
    sParameter<bool, cComponent>              p_activateInfoLogs;  // true = show log_info lines
    sParameter<std::string, cComponent>       p_RegistryUri;       // where the SIL Kit registry runs
    sParameter<std::string, cComponent>       p_EthNetworkName;    // SIL Kit Ethernet network to listen on
    sParameter<sPathParameter, cComponent>    p_ParticipantConfig; // optional SIL Kit YAML config file
    sParameter<sIntegerParameter, cComponent> p_EtherTypeFilter;   // 0 = accept all, else only this EtherType
    sParameter<sIntegerParameter, cComponent> p_VirtualTimeStep_us;// SIL Kit step in microseconds, 0 = no virtual time
    sParameter<bool, cComponent>              p_EnableCan;         // DUMMY: CAN path not implemented yet

    // ---- i_ inputs ----
    sInput<sEthFrame, cComponent>   i_EthFrame;      // raw frame in

    // ---- o_ outputs ----
    sOutput<sEthPayload, cComponent> o_EthPayload;   // parsed frame out

    // ---- t_ trigger (only one per component) ----
    sTrigger<cComponent> t_trigger;

    // Pure virtual: the framework layer (cROSnode) decides HOW to publish.
    virtual void provideEthPayloadFcn(uint64_t timestamp) = 0;

    // Small counters, handy for checking the pipeline.
    uint64_t framesReceived() const { return m_received; }
    uint64_t framesForwarded() const { return m_forwarded; }

protected:
    // Life-cycle steps called by cCore_StateMachine (Template Method).
    bool comp_init() override;
    bool comp_start() override;
    bool comp_stop() override;
    bool comp_deinit() override;

    // Called by i_EthFrame each time a frame arrives (only while Active).
    void processEthFrameInput();

    // Called by t_trigger (ROS2 service "Trigger_SilKit_Eth_Bridge").
    bool TriggerFcn();

private:
    void changePara_activateLogging(bool newValue);

    uint64_t m_received = 0;
    uint64_t m_forwarded = 0;
    uint64_t m_filtered = 0;
};
