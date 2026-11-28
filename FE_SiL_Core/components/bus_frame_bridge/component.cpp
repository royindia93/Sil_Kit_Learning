// =============================================================================
// bus_frame_bridge / component.cpp   -  logic only. No SIL Kit, no ROS2, no Ethernet, no CAN.
// =============================================================================
#include "component.h"

cComponent::cComponent()
    : cCore_Component(COMPONENT_NAME, "Forwards frames from any bus channel, optionally filtered by id")
    , p_activateInfoLogs(this)
    , p_RegistryUri(this)
    , p_ParticipantName(this)
    , p_Channels(this)
    , p_ParticipantConfig(this)
    , p_VirtualTimeStep_us(this)
    , p_IdFilter(this)
{
    p_activateInfoLogs.defineParameter("Activate_Info_Logs", "Print info logs", false,
                                       &cComponent::changePara_activateLogging);
    p_RegistryUri.defineParameter("Registry_Uri", "SIL Kit registry address", std::string("silkit://localhost:8500"));
    p_ParticipantName.defineParameter("Participant_Name", "SIL Kit participant name, unique per lane",
                                      std::string(COMPONENT_NAME));
    p_Channels.defineParameter("Channels", "Bus channels as TYPE:NETWORK;... (ETHERNET, CAN, PUBSUB)",
                               std::string("ETHERNET:ETH1;CAN:CAN1"));

    sPathParameter cfg;
    cfg.isOptional = true;
    p_ParticipantConfig.defineParameter("Participant_Config", "Optional SIL Kit participant YAML", cfg);

    sIntegerParameter step;
    step.value = 1000; step.minimum = 0; step.maximum = 1000000;
    p_VirtualTimeStep_us.defineParameter("VirtualTime_Step_us", "SIL Kit virtual time step in us (0 = off)", step);

    sIntegerParameter filter;            // one number works for every bus: EtherType or CAN id
    filter.value = 0; filter.minimum = 0; filter.maximum = 0x1FFFFFFF;
    p_IdFilter.defineParameter("Id_Filter", "Only forward frames with this id (0 = all)", filter);

    i_BusFrame.defineInput("BusFrame", "Frame from any bus channel", this, &cComponent::processBusFrameInput);
    o_BusFrame.defineOutput("BusFrameOut", "Forwarded frame", this, &cComponent::provideBusFrameFcn);
    t_trigger.defineTrigger(std::string("Trigger_") + COMPONENT_NAME, &cComponent::TriggerFcn);
}

bool cComponent::comp_init()
{
    for (auto& c : m_receivedPerBus) c = 0;
    m_forwarded = m_filtered = m_outOfOrder = 0;
    m_lastTimestamp_ns = 0;
    return true;
}
bool cComponent::comp_start()  { log_info("started"); return true; }
bool cComponent::comp_stop()   { log_info("stopped"); return true; }
bool cComponent::comp_deinit() { return true; }

// The whole logic now reads the same for Ethernet, CAN or anything else.
void cComponent::processBusFrameInput()
{
    const sBusFrame& in = i_BusFrame.data[0];

    const auto busIndex = static_cast<uint8_t>(in.bus);
    if (busIndex < BUS_TYPE_COUNT) ++m_receivedPerBus[busIndex];

    // Determinism check: inside one lane, simulation time must never go backwards.
    if (in.timestamp_ns != 0 && in.timestamp_ns < m_lastTimestamp_ns) {
        ++m_outOfOrder;
        log_warn("%s frame on %s is older than the previous frame", toString(in.bus), in.channel);
    }
    if (in.timestamp_ns > m_lastTimestamp_ns) m_lastTimestamp_ns = in.timestamp_ns;

    if (in.payload_length > BUS_MAX_PAYLOAD_BYTES) {
        log_warn("Dropped %s frame with invalid payload length %u", toString(in.bus),
                 static_cast<unsigned>(in.payload_length));
        return;
    }

    const int64_t wanted = p_IdFilter.value.value;
    if (wanted != 0 && static_cast<uint32_t>(wanted) != in.id) {
        ++m_filtered;
        return;
    }

    sBusFrame out = in;                               // your processing would go here
    o_BusFrame.initData(sizeof(sBusFrame));
    o_BusFrame.assignData(&out);
    o_BusFrame.sendData(out.timestamp_ns, this);
    ++m_forwarded;

    log_info("Forwarded %s frame on %s: id 0x%X, %u bytes", toString(in.bus), in.channel,
             static_cast<unsigned>(in.id), static_cast<unsigned>(in.payload_length));
}

bool cComponent::TriggerFcn()
{
    if (*getState() != eState::Active) return false;
    auto n = [this](eBusType t) { return static_cast<unsigned long long>(m_receivedPerBus[static_cast<int>(t)]); };
    log_warn("[%s] Received ETHERNET %llu, CAN %llu, PUBSUB %llu; forwarded %llu, filtered %llu, out of order %llu",
             p_ParticipantName.value.c_str(), n(eBusType::Ethernet), n(eBusType::Can), n(eBusType::PubSub),
             static_cast<unsigned long long>(m_forwarded), static_cast<unsigned long long>(m_filtered),
             static_cast<unsigned long long>(m_outOfOrder));
    return true;
}

void cComponent::changePara_activateLogging(bool newValue)
{
    setLogLevel(newValue ? LogLevel::info : LogLevel::warn);
}
