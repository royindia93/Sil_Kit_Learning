// =============================================================================
// tools/bus_test_sender  -  plays the part of VEOS for testing.
// Joins SIL Kit as "VEOS_Stub" and, in simulation time, sends AT THE SAME TIME STAMP:
//   - Ethernet frames on ETH1 (EtherType 0x88B5, frame 1 with a VLAN tag, plus one IPv4 frame)
//   - CAN frames on CAN1 (CAN id 0x123, 8 data bytes)
//   - Pub/Sub messages on topics RadarObjects and CameraObjects (like sensor object lists)
// so the parallel lanes all get input in the same simulation step, as from a real VEOS model.
//
// Usage:  bus_test_sender [registryUri] [count] [stepUs]
//         defaults:  silkit://localhost:8500  3  1000      (stepUs 0 = no virtual time)
// =============================================================================
#include <chrono>
#include <cstdint>
#include <functional>
#include <future>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "silkit/SilKit.hpp"
#include "silkit/services/can/all.hpp"
#include "silkit/services/ethernet/all.hpp"
#include "silkit/services/orchestration/all.hpp"
#include "silkit/services/pubsub/all.hpp"

using namespace SilKit::Services;

static std::vector<uint8_t> makeEthFrame(uint16_t etherType, const std::string& text, bool vlan)
{
    std::vector<uint8_t> f = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x02, 0x00, 0x00, 0x00, 0x00, 0x01};
    if (vlan) f.insert(f.end(), {0x81, 0x00, 0x00, 42});
    f.push_back(static_cast<uint8_t>(etherType >> 8));
    f.push_back(static_cast<uint8_t>(etherType & 0xFF));
    f.insert(f.end(), text.begin(), text.end());
    while (f.size() < 60) f.push_back(0);
    return f;
}

int main(int argc, char** argv)
{
    const std::string registry = argc > 1 ? argv[1] : "silkit://localhost:8500";
    const int count            = argc > 2 ? std::stoi(argv[2]) : 3;
    const long stepUs          = argc > 3 ? std::stol(argv[3]) : 1000;

    try {
        auto participant = SilKit::CreateParticipant(SilKit::Config::ParticipantConfigurationFromString(""),
                                                     "VEOS_Stub", registry);
        auto* eth = participant->CreateEthernetController("Eth_ETH1", "ETH1");
        auto* can = participant->CreateCanController("Can_CAN1", "CAN1");
        auto* radar = participant->CreateDataPublisher("Pub_RadarObjects",
                                                       PubSub::PubSubSpec{"RadarObjects", "application/octet-stream"}, 0);
        auto* camera = participant->CreateDataPublisher("Pub_CameraObjects",
                                                        PubSub::PubSubSpec{"CameraObjects", "application/octet-stream"}, 0);
        auto* lifecycle = participant->CreateLifecycleService({Orchestration::OperationMode::Autonomous});
        lifecycle->SetCommunicationReadyHandler([eth, can] {
            eth->Activate();
            can->SetBaudRate(500'000, 2'000'000, 0);
            can->Start();
        });

        // A list of "send moments". Each moment sends on every channel at once (one simulation step).
        std::vector<std::vector<uint8_t>> keep;      // keeps the bytes alive while sending
        std::vector<std::function<void(uint64_t)>> actions;
        for (int i = 0; i < count; ++i) {
            keep.push_back(makeEthFrame(0x88B5, "radar object " + std::to_string(i), i == 1));
            const size_t k = keep.size() - 1;
            keep.push_back({0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, static_cast<uint8_t>(i)});
            const size_t c = keep.size() - 1;
            const std::string r = "radar targets #" + std::to_string(i);
            keep.emplace_back(r.begin(), r.end());
            const size_t rk = keep.size() - 1;
            const std::string cam = "camera objects #" + std::to_string(i);
            keep.emplace_back(cam.begin(), cam.end());
            const size_t ck = keep.size() - 1;
            actions.push_back([&, k, c, rk, ck, i](uint64_t t) {
                eth->SendFrame(Ethernet::EthernetFrame{SilKit::Util::ToSpan(keep[k])});
                std::cout << "t=" << t << " ns  ETH1  EtherType 0x88B5  radar object " << i << std::endl;
                radar->Publish(SilKit::Util::ToSpan(keep[rk]));
                camera->Publish(SilKit::Util::ToSpan(keep[ck]));
                std::cout << "t=" << t << " ns  PUBSUB RadarObjects + CameraObjects  #" << i << std::endl;
                Can::CanFrame frame{};
                frame.canId = 0x123;
                frame.dlc = 8;
                frame.dataField = SilKit::Util::ToSpan(keep[c]);
                can->SendFrame(frame);
                std::cout << "t=" << t << " ns  CAN1  id 0x123  counter " << i << std::endl;
            });
        }
        keep.push_back(makeEthFrame(0x0800, "an IPv4 frame", false));
        const size_t last = keep.size() - 1;
        actions.push_back([&, last](uint64_t t) {
            eth->SendFrame(Ethernet::EthernetFrame{SilKit::Util::ToSpan(keep[last])});
            std::cout << "t=" << t << " ns  ETH1  EtherType 0x0800" << std::endl;
        });

        std::promise<void> allSent;
        size_t next = 0;
        auto sendNext = [&](uint64_t now) {
            if (next >= actions.size()) return;
            actions[next](now);
            if (++next == actions.size()) allSent.set_value();
        };

        if (stepUs > 0) {
            auto* timeSync = lifecycle->CreateTimeSyncService();
            uint64_t stepIndex = 0;
            timeSync->SetSimulationStepHandler(
                [&](std::chrono::nanoseconds now, std::chrono::nanoseconds) {
                    if (stepIndex >= 500 && (stepIndex - 500) % 50 == 0) sendNext(static_cast<uint64_t>(now.count()));
                    ++stepIndex;
                },
                std::chrono::microseconds(stepUs));
        }
        auto finalState = lifecycle->StartLifecycle();
        if (stepUs <= 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            while (next < actions.size()) { sendNext(0); std::this_thread::sleep_for(std::chrono::milliseconds(50)); }
        }
        allSent.get_future().wait();
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        lifecycle->Stop("test sender done");
        finalState.get();
    } catch (const std::exception& e) {
        std::cerr << "bus_test_sender: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
