// =============================================================================
// core/frameworks/SILKIT/SilKit_Endpoint.h
//
// A small, reusable "seat on the SIL Kit bus" for any FE_SiL_Core framework node.
// The ROS2 node (cROSnode) owns one of these and uses it as its data SOURCE.
// It knows nothing about any component: it only hands raw bytes to a callback.
//
//   connect()               -> joins the SIL Kit simulation (needs a running registry)
//   addEthernetReceiver()   -> listens on one Ethernet network            (REAL)
//   addCanReceiver()        -> listens on one CAN network                 (DUMMY for now)
//   start() / stop()        -> runs / ends the SIL Kit life cycle
//
// Life cycle used here: "Autonomous". The participant starts on its own, without a
// system controller. Two timing choices:
//   - enableVirtualTime(step) called  -> joins SIL Kit virtual time (lock-step, design doc 6.6).
//                                       Frame timestamps are simulation time.
//   - not called                      -> no virtual time (soft sync). Frames then arrive with
//                                       an "unknown" timestamp, which we pass on as 0.
// =============================================================================
#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <vector>

#include "silkit/SilKit.hpp"
#include "silkit/services/ethernet/all.hpp"
#include "silkit/services/orchestration/all.hpp"

class cSilKitEndpoint {
public:
    // What we call when an Ethernet frame arrives: time (ns), pointer to bytes, number of bytes.
    using EthHandler = std::function<void(uint64_t timestamp_ns, const uint8_t* data, size_t length)>;
    // DUMMY: same idea for CAN, not wired yet.
    using CanHandler = std::function<void(uint64_t timestamp_ns, uint32_t canId, const uint8_t* data, size_t length)>;

    // Step 1: join the simulation. Returns false and fills 'error' if it fails
    // (most common reason: sil-kit-registry is not running).
    bool connect(const std::string& participantName, const std::string& registryUri,
                 const std::string& configFile, std::string& error)
    {
        try {
            auto config = configFile.empty()
                              ? SilKit::Config::ParticipantConfigurationFromString("")   // built-in defaults
                              : SilKit::Config::ParticipantConfigurationFromFile(configFile);
            m_participant = SilKit::CreateParticipant(config, participantName, registryUri);
            m_lifecycle = m_participant->CreateLifecycleService(
                {SilKit::Services::Orchestration::OperationMode::Autonomous});
            return true;
        } catch (const std::exception& e) {
            error = e.what();
            m_participant.reset();
            return false;
        }
    }

    // Step 2 (REAL): listen to one Ethernet network. Call before start().
    // 'controllerName' must be unique inside this participant; 'networkName' must match
    // the sender's network name (for example "ETH1"), that is how SIL Kit connects them.
    bool addEthernetReceiver(const std::string& controllerName, const std::string& networkName, EthHandler onFrame)
    {
        if (!m_participant) return false;
        using namespace SilKit::Services::Ethernet;
        IEthernetController* eth = m_participant->CreateEthernetController(controllerName, networkName);

        // This lambda runs on SIL Kit's own thread every time a frame arrives.
        // Keep it short: convert and pass on, no heavy work here.
        eth->AddFrameHandler([onFrame](IEthernetController*, const EthernetFrameEvent& ev) {
            // Without virtual time SIL Kit has no simulation clock and marks the time as
            // unknown (a negative or maximum value). We pass 0 so nobody mistakes it for a time.
            const auto t = ev.timestamp.count();
            const bool known = t >= 0 && t != std::chrono::nanoseconds::max().count();
            onFrame(known ? static_cast<uint64_t>(t) : 0u, ev.frame.raw.data(), ev.frame.raw.size());
        });
        m_ethControllers.push_back(eth);
        return true;
    }

    // Step 2 (DUMMY): CAN receive. Kept so the interface is complete; returns false for now.
    // TODO: m_participant->CreateCanController(name, network) + AddFrameHandler + Start().
    bool addCanReceiver(const std::string& /*controllerName*/, const std::string& /*networkName*/, CanHandler /*onFrame*/)
    {
        return false;
    }

    // Step 2b (optional): take part in SIL Kit virtual time with this step size.
    // 'onStep' runs once per step on SIL Kit's thread (may be empty). Call before start().
    using StepHandler = std::function<void(uint64_t now_ns, uint64_t step_ns)>;
    bool enableVirtualTime(std::chrono::nanoseconds step, StepHandler onStep)
    {
        if (!m_participant || m_running || step.count() <= 0) return false;
        auto* timeSync = m_lifecycle->CreateTimeSyncService();
        timeSync->SetSimulationStepHandler(
            [onStep](std::chrono::nanoseconds now, std::chrono::nanoseconds dt) {
                if (onStep) onStep(static_cast<uint64_t>(now.count()), static_cast<uint64_t>(dt.count()));
            },
            step);
        return true;
    }

    // Step 3: start the SIL Kit life cycle. Ethernet controllers are switched on as soon as
    // communication is ready (this callback runs with and without virtual time).
    bool start()
    {
        if (!m_participant || m_running) return false;
        m_lifecycle->SetCommunicationReadyHandler([this] {
            for (auto* eth : m_ethControllers) eth->Activate();
        });
        m_finalState = m_lifecycle->StartLifecycle();   // returns immediately; runs in the background
        m_running = true;
        return true;
    }

    // Step 4: leave the simulation cleanly. Safe to call more than once.
    void stop()
    {
        if (!m_running) return;
        try {
            m_lifecycle->Stop("FE_SiL_Core node stopping");
            m_finalState.wait_for(std::chrono::seconds(5));
        } catch (const std::exception&) {
            // Stop() throws if the participant was not Running yet; nothing else to clean up.
        }
        m_running = false;
    }

    ~cSilKitEndpoint() { stop(); }

    // The SIL Kit logger, for framework log messages. nullptr before connect().
    SilKit::Services::Logging::ILogger* logger() { return m_participant ? m_participant->GetLogger() : nullptr; }

private:
    std::unique_ptr<SilKit::IParticipant> m_participant;
    SilKit::Services::Orchestration::ILifecycleService* m_lifecycle{nullptr};
    std::vector<SilKit::Services::Ethernet::IEthernetController*> m_ethControllers;
    std::future<SilKit::Services::Orchestration::ParticipantState> m_finalState;
    bool m_running{false};
};
