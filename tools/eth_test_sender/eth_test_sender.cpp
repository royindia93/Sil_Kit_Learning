// =============================================================================
// tools/eth_test_sender  -  plays the part of VEOS (or sim_gateway) for testing.
// Joins SIL Kit as "VEOS_Stub", sends a few Ethernet frames on network ETH1, then leaves.
//
// Usage:  eth_test_sender [registryUri] [networkName] [count] [stepUs]
//         defaults:  silkit://localhost:8500  ETH1  5  1000   (stepUs 0 = no virtual time)
// =============================================================================
#include <chrono>
#include <cstdint>
#include <future>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "silkit/SilKit.hpp"
#include "silkit/services/ethernet/all.hpp"
#include "silkit/services/orchestration/all.hpp"

using namespace SilKit::Services;

// Build one Ethernet frame: 6 bytes destination, 6 bytes source, 2 bytes EtherType, payload.
static std::vector<uint8_t> makeFrame(uint16_t etherType, const std::string& text, bool vlan)
{
    std::vector<uint8_t> f = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,     // destination: broadcast
                              0x02, 0x00, 0x00, 0x00, 0x00, 0x01};    // source: a made-up address
    if (vlan) {                                                       // optional VLAN tag, id 42
        f.insert(f.end(), {0x81, 0x00, 0x00, 42});
    }
    f.push_back(static_cast<uint8_t>(etherType >> 8));                // EtherType, high byte first
    f.push_back(static_cast<uint8_t>(etherType & 0xFF));
    f.insert(f.end(), text.begin(), text.end());
    while (f.size() < 60) f.push_back(0);                             // Ethernet minimum size (no checksum)
    return f;
}

int main(int argc, char** argv)
{
    const std::string registry = argc > 1 ? argv[1] : "silkit://localhost:8500";
    const std::string network  = argc > 2 ? argv[2] : "ETH1";
    const int count            = argc > 3 ? std::stoi(argv[3]) : 5;
    const long stepUs          = argc > 4 ? std::stol(argv[4]) : 1000;   // 0 = no virtual time

    try {
        auto config = SilKit::Config::ParticipantConfigurationFromString("");
        auto participant = SilKit::CreateParticipant(config, "VEOS_Stub", registry);
        auto* eth = participant->CreateEthernetController("Eth_" + network, network);
        auto* lifecycle = participant->CreateLifecycleService({Orchestration::OperationMode::Autonomous});
        lifecycle->SetCommunicationReadyHandler([eth] { eth->Activate(); });

        // The frames to send: 'count' test frames (frame 1 has a VLAN tag) and one IPv4 frame.
        std::vector<std::vector<uint8_t>> frames;
        for (int i = 0; i < count; ++i) frames.push_back(makeFrame(0x88B5, "radar object " + std::to_string(i), i == 1));
        frames.push_back(makeFrame(0x0800, "an IPv4 frame the filter can drop", false));

        std::promise<void> allSent;
        size_t next = 0;
        auto sendNext = [&](uint64_t now_ns) {
            if (next >= frames.size()) return;
            eth->SendFrame(Ethernet::EthernetFrame{SilKit::Util::ToSpan(frames[next])});
            std::cout << "sent frame " << next << " at t=" << now_ns << " ns" << std::endl;
            if (++next == frames.size()) allSent.set_value();
        };

        if (stepUs > 0) {
            // Virtual time: send one frame every 100 steps, starting at step 500 so the
            // receiver has joined. All timing is simulation time, not the wall clock.
            auto* timeSync = lifecycle->CreateTimeSyncService();
            uint64_t stepIndex = 0;
            timeSync->SetSimulationStepHandler(
                [&](std::chrono::nanoseconds now, std::chrono::nanoseconds) {
                    if (stepIndex >= 500 && (stepIndex - 500) % 100 == 0) sendNext(static_cast<uint64_t>(now.count()));
                    ++stepIndex;
                },
                std::chrono::microseconds(stepUs));
        }

        auto finalState = lifecycle->StartLifecycle();

        if (stepUs <= 0) {
            // No virtual time: send from this thread with real-time pauses.
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            while (next < frames.size()) {
                sendNext(0);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }
        allSent.get_future().wait();
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        lifecycle->Stop("test sender done");
        finalState.get();
    } catch (const std::exception& e) {
        std::cerr << "eth_test_sender: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
