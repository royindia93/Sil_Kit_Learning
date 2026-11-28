// =============================================================================
// bus_frame_bridge / component.h          (version 2 of silkit_eth_bridge)
//
// WHAT CHANGED AND WHY
//   Version 1 parsed Ethernet headers inside processEthFrameInput(). That tied the
//   component to one controller type: CAN or LIN would need new component code.
//   Now the bus details live in connectors below the framework layer
//   (core/frameworks/SILKIT/connectors/*Connector.h). The component only sees sBusFrame,
//   a neutral "frame from some bus", so it is independent of:
//     - the framework   (ROS2 / ADTF / plain SIL Kit)   -> cROSnode, ADTF filter...
//     - the platform    (SIL Kit, VEOS CoSim, Synopsys)  -> cSilKitEndpoint, sim_gateway
//     - the controller  (Ethernet / CAN / LIN...)        -> cEthernetConnector, cCanConnector
//
// PARALLEL SENSOR LANES
//   One instance of this component = one "lane" (e.g. camera, radar, vehicle bus).
//   Run several instances side by side, each with its own Participant_Name and Channels.
//   They run in parallel (separate processes), and SIL Kit virtual time keeps them in
//   step: no lane moves past time t until every lane has finished time t.
//   Inside one lane, frames are handled one at a time in time order (deterministic).
//
// Includes: only Core_Component.h and the neutral BusFrame.h.
// =============================================================================
#pragma once

#include <cstdint>
#include <string>
#include "BusFrame.h"          // core/interfaces: sBusFrame, eBusType (no SIL Kit inside)
#include "Core_Component.h"

#define COMPONENT_NAME "Bus_Frame_Bridge"

class cComponent : public cCore_Component {
public:
    cComponent();
    virtual ~cComponent() = default;

    // ---- p_ parameters ----
    sParameter<bool, cComponent>              p_activateInfoLogs;
    sParameter<std::string, cComponent>       p_RegistryUri;        // read by the framework layer
    sParameter<std::string, cComponent>       p_ParticipantName;    // unique per lane, e.g. "Lane_Radar" (framework layer)
    sParameter<std::string, cComponent>       p_Channels;           // e.g. "ETHERNET:ETH1;CAN:CAN1" (framework layer)
    sParameter<sPathParameter, cComponent>    p_ParticipantConfig;  // optional SIL Kit YAML (framework layer)
    sParameter<sIntegerParameter, cComponent> p_VirtualTimeStep_us; // 0 = no virtual time (framework layer)
    sParameter<sIntegerParameter, cComponent> p_IdFilter;           // 0 = all; else only this id (EtherType or CAN id)

    // ---- i_ / o_ ports: one neutral type in, the same type out ----
    sInput<sBusFrame, cComponent>  i_BusFrame;
    sOutput<sBusFrame, cComponent> o_BusFrame;

    // ---- t_ trigger ----
    sTrigger<cComponent> t_trigger;

    virtual void provideBusFrameFcn(uint64_t timestamp) = 0;   // the framework layer publishes

    uint64_t framesForwarded() const { return m_forwarded; }
    uint64_t framesOutOfOrder() const { return m_outOfOrder; }

protected:
    bool comp_init() override;
    bool comp_start() override;
    bool comp_stop() override;
    bool comp_deinit() override;

    void processBusFrameInput();
    bool TriggerFcn();

private:
    void changePara_activateLogging(bool newValue);

    // counters per bus type, indexed by eBusType
    uint64_t m_receivedPerBus[BUS_TYPE_COUNT] = {};
    uint64_t m_forwarded = 0;
    uint64_t m_filtered = 0;
    uint64_t m_lastTimestamp_ns = 0;   // to check that time never goes backwards in this lane
    uint64_t m_outOfOrder = 0;
};
