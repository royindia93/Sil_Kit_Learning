// =============================================================================
// core/frameworks/SILKIT/SilKit_Endpoint.h
//
// Our seat on the SIL Kit bus. Version 2: it no longer knows Ethernet or CAN.
// It asks the factory for a connector per channel and receives neutral sBusFrame values.
//
//   connect()            -> join the simulation (needs a running sil-kit-registry)
//   addChannel()         -> one connector per bus channel, e.g. (Ethernet, "ETH1"), (Can, "CAN1")
//   enableVirtualTime()  -> optional lock-step simulation time (design doc 6.6)
//   start() / stop()     -> run / end the SIL Kit life cycle ("Autonomous" mode)
// =============================================================================
#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <vector>

#include "connectors/ConnectorFactory.h"
#include "silkit/SilKit.hpp"
#include "silkit/services/orchestration/all.hpp"

class cSilKitEndpoint {
public:
    using FrameHandler = IBusConnector::FrameHandler;     // void(const sBusFrame&)
    using StepHandler = std::function<void(uint64_t now_ns, uint64_t step_ns)>;

    bool connect(const std::string& participantName, const std::string& registryUri,
                 const std::string& configFile, std::string& error)
    {
        try {
            auto config = configFile.empty() ? SilKit::Config::ParticipantConfigurationFromString("")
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

    // One call per channel, before start(). Returns false for a bus type that has no connector yet.
    bool addChannel(eBusType type, const std::string& network, FrameHandler onFrame)
    {
        if (!m_participant || m_running) return false;
        auto connector = makeConnector(type);
        if (!connector || !connector->attach(*m_participant, network, std::move(onFrame))) return false;
        m_connectors.push_back(std::move(connector));
        return true;
    }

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

    bool start()
    {
        if (!m_participant || m_running) return false;
        m_lifecycle->SetCommunicationReadyHandler([this] {
            for (auto& a : m_connectors) a->activate();     // every controller, whatever its bus
        });
        m_finalState = m_lifecycle->StartLifecycle();
        m_running = true;
        return true;
    }

    void stop()
    {
        if (!m_running) return;
        try {
            m_lifecycle->Stop("FE_SiL_Core node stopping");
            m_finalState.wait_for(std::chrono::seconds(5));
        } catch (const std::exception&) {
        }
        m_running = false;
    }

    ~cSilKitEndpoint() { stop(); }

    size_t channelCount() const { return m_connectors.size(); }
    SilKit::Services::Logging::ILogger* logger() { return m_participant ? m_participant->GetLogger() : nullptr; }

private:
    std::unique_ptr<SilKit::IParticipant> m_participant;
    SilKit::Services::Orchestration::ILifecycleService* m_lifecycle{nullptr};
    std::vector<std::unique_ptr<IBusConnector>> m_connectors;
    std::future<SilKit::Services::Orchestration::ParticipantState> m_finalState;
    bool m_running{false};
};
