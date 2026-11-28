// =============================================================================
// sim_gateway / backends/ISimulatorBackend.h
// The contract every simulator adapter fills in (design doc section 8.5).
// =============================================================================
#pragma once
#include <cstdint>
#include <string>
#include <vector>

enum class eBusType { CAN, LIN, ETHERNET, FLEXRAY };
enum class eTimeAuthority { SilKit, Simulator };

struct sBusFrame {
    eBusType bus = eBusType::ETHERNET;
    uint16_t channelId = 0;              // index into the gateway's route table
    uint32_t id = 0;                     // CAN id; unused for Ethernet
    std::vector<uint8_t> payload;
    uint64_t timestamp_ns = 0;
};
struct sSignalSample { std::string name; double value = 0.0; uint64_t timestamp_ns = 0; };

class ISimulatorBackend {
public:
    virtual ~ISimulatorBackend() = default;
    virtual bool connect(const std::string& configFile) = 0;
    virtual void disconnect() = 0;
    virtual eTimeAuthority timeAuthority() const = 0;
    virtual bool step(uint64_t now_ns, uint64_t dt_ns) = 0;
    virtual bool readFrames(std::vector<sBusFrame>& out) = 0;
    virtual bool writeFrame(const sBusFrame& frame) = 0;
    virtual bool readSignals(std::vector<sSignalSample>& out) = 0;
    virtual bool writeSignal(const sSignalSample& sample) = 0;
};
