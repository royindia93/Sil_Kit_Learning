// =============================================================================
// silkit_eth_bridge / component.cpp   -  the logic. No SIL Kit, no ROS2 in here.
// =============================================================================
#include "component.h"

cComponent::cComponent()
    : cCore_Component(COMPONENT_NAME, "Receives Ethernet frames from SIL Kit and forwards the parsed payload")
    // Parameters have only one constructor: they need a logger, which is 'this'.
    , p_activateInfoLogs(this)
    , p_RegistryUri(this)
    , p_EthNetworkName(this)
    , p_ParticipantConfig(this)
    , p_EtherTypeFilter(this)
    , p_VirtualTimeStep_us(this)
    , p_EnableCan(this)
{
    // ---- parameters: name (no spaces), description, default value, optional callback ----
    p_activateInfoLogs.defineParameter("Activate_Info_Logs", "Print info logs", false,
                                       &cComponent::changePara_activateLogging);
    p_RegistryUri.defineParameter("Registry_Uri", "SIL Kit registry address", std::string("silkit://localhost:8500"));
    p_EthNetworkName.defineParameter("Eth_Network_Name", "SIL Kit Ethernet network name", std::string("ETH1"));

    sPathParameter cfg;                 // empty path = use SIL Kit's built-in defaults
    cfg.isOptional = true;
    p_ParticipantConfig.defineParameter("Participant_Config", "Optional SIL Kit participant YAML", cfg);

    sIntegerParameter filter;           // 0 means "let every EtherType through"
    filter.value = 0; filter.minimum = 0; filter.maximum = 0xFFFF;
    p_EtherTypeFilter.defineParameter("EtherType_Filter", "Only forward this EtherType (0 = all)", filter);

    sIntegerParameter step;             // 1000 us = 1 ms simulation step; 0 = do not join virtual time
    step.value = 1000; step.minimum = 0; step.maximum = 1000000;
    p_VirtualTimeStep_us.defineParameter("VirtualTime_Step_us", "SIL Kit virtual time step in us (0 = off)", step);

    p_EnableCan.defineParameter("Enable_Can", "DUMMY: CAN receive is not implemented yet", false);

    // ---- input: when a frame arrives, call processEthFrameInput ----
    i_EthFrame.defineInput("EthFrame", "Raw Ethernet frame from SIL Kit", this, &cComponent::processEthFrameInput);

    // ---- output: when we send, the framework's provideEthPayloadFcn publishes it ----
    // The output name is also the ROS2 topic name ("EthPayload"); remap it in the launch file.
    o_EthPayload.defineOutput("EthPayload", "Parsed Ethernet frame", this, &cComponent::provideEthPayloadFcn);

    // ---- trigger: name must be "Trigger_" + COMPONENT_NAME ----
    t_trigger.defineTrigger(std::string("Trigger_") + COMPONENT_NAME, &cComponent::TriggerFcn);
}

bool cComponent::comp_init()
{
    m_received = m_forwarded = m_filtered = 0;
    if (p_EthNetworkName.value.empty()) {
        log_error("Eth_Network_Name is empty");
        return false;                       // false = init failed (ADTF needs this too)
    }
    return true;
}

bool cComponent::comp_start()  { log_info("started"); return true; }
bool cComponent::comp_stop()   { log_info("stopped"); return true; }
bool cComponent::comp_deinit() { return true; }

// -----------------------------------------------------------------------------
// The real work. An Ethernet frame looks like this (byte positions):
//   0..5   destination MAC
//   6..11  source MAC
//   12..13 EtherType (big-endian: high byte first)
//          if EtherType is 0x8100 there is a VLAN tag: 2 bytes tag, then the real EtherType
//   rest   payload
// -----------------------------------------------------------------------------
void cComponent::processEthFrameInput()
{
    const sEthFrame& in = i_EthFrame.data[0];   // the frame sInput just stored for us
    ++m_received;

    if (in.length < 14 || in.length > ETH_MAX_FRAME_BYTES) {
        log_warn("Dropped frame with invalid length %u", static_cast<unsigned>(in.length));
        return;
    }

    sEthPayload out;                             // starts all zero
    out.timestamp_ns = in.timestamp_ns;
    std::copy(in.bytes + 0, in.bytes + 6, out.dst_mac);
    std::copy(in.bytes + 6, in.bytes + 12, out.src_mac);

    uint32_t pos = 12;                           // where the EtherType starts
    uint16_t etherType = static_cast<uint16_t>((in.bytes[pos] << 8) | in.bytes[pos + 1]);
    if (etherType == 0x8100 && in.length >= 18) {                     // VLAN-tagged frame
        out.vlan_id = static_cast<uint16_t>(((in.bytes[14] << 8) | in.bytes[15]) & 0x0FFF);
        pos = 16;
        etherType = static_cast<uint16_t>((in.bytes[pos] << 8) | in.bytes[pos + 1]);
    }
    out.ether_type = etherType;
    pos += 2;                                    // payload starts after the EtherType

    const int64_t wanted = p_EtherTypeFilter.value.value;
    if (wanted != 0 && wanted != etherType) {
        ++m_filtered;
        return;                                  // not the data we are interested in
    }

    out.payload_length = in.length - pos;
    std::copy(in.bytes + pos, in.bytes + in.length, out.payload);

    // FE_SiL_Core output pattern: initData -> assignData -> sendData
    o_EthPayload.initData(sizeof(sEthPayload));
    o_EthPayload.assignData(&out);
    o_EthPayload.sendData(out.timestamp_ns, this);   // calls provideEthPayloadFcn() when Active
    ++m_forwarded;

    log_info("Forwarded frame: EtherType 0x%04X, %u payload bytes",
             static_cast<unsigned>(etherType), static_cast<unsigned>(out.payload_length));
}

bool cComponent::TriggerFcn()
{
    if (*getState() != eState::Active) return false;
    log_warn("Frames received %llu, forwarded %llu, filtered %llu",
             static_cast<unsigned long long>(m_received),
             static_cast<unsigned long long>(m_forwarded),
             static_cast<unsigned long long>(m_filtered));
    return true;
}

void cComponent::changePara_activateLogging(bool newValue)
{
    setLogLevel(newValue ? LogLevel::info : LogLevel::warn);
}
