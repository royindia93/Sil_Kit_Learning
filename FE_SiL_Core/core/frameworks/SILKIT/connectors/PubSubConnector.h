// =============================================================================
// core/frameworks/SILKIT/connectors/PubSubConnector.h
//
// Everything that is "SIL Kit Pub/Sub" lives here. Use it for sensor data that is not a
// vehicle bus: radar targets, lidar objects, camera object lists, ground truth.
// The channel name is the topic, e.g. "PUBSUB:RadarObjects".
//
// Size limit: sBusFrame carries up to BUS_MAX_PAYLOAD_BYTES (1522). Object lists fit.
// Raw camera images or lidar point clouds do NOT; they need their own large message type
// (see README, "Big sensor data"). Bigger messages are cut and marked with flags = 1.
// =============================================================================
#pragma once

#include <algorithm>
#include "IBusConnector.h"
#include "silkit/services/pubsub/all.hpp"

constexpr const char* PUBSUB_MEDIA_TYPE = "application/octet-stream";
constexpr uint32_t PUBSUB_FLAG_TRUNCATED = 1;

class cPubSubConnector : public IBusConnector {
public:
    eBusType busType() const override { return eBusType::PubSub; }

    bool attach(SilKit::IParticipant& participant, const std::string& topic, FrameHandler onFrame) override
    {
        using namespace SilKit::Services::PubSub;
        PubSubSpec spec{topic, PUBSUB_MEDIA_TYPE};
        m_subscriber = participant.CreateDataSubscriber(
            "Sub_" + topic, spec, [topic, onFrame](IDataSubscriber*, const DataMessageEvent& ev) {
                sBusFrame f;
                f.bus = eBusType::PubSub;
                f.timestamp_ns = toSimTimeNs(ev.timestamp);
                setChannel(f, topic);
                const size_t n = std::min<size_t>(ev.data.size(), BUS_MAX_PAYLOAD_BYTES);
                if (n < ev.data.size()) f.flags = PUBSUB_FLAG_TRUNCATED;
                f.payload_length = static_cast<uint32_t>(n);
                std::copy(ev.data.begin(), ev.data.begin() + n, f.payload);
                onFrame(f);
            });
        return m_subscriber != nullptr;
    }

    void activate() override {}   // a subscriber receives as soon as it exists; nothing to switch on

private:
    SilKit::Services::PubSub::IDataSubscriber* m_subscriber{nullptr};
};
