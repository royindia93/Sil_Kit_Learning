// =============================================================================
// core/frameworks/SILKIT/connectors/ConnectorFactory.h
//
// The ONLY place that names concrete connectors. Adding LIN later = one class + one line here.
// Also turns the channel parameter text "ETHERNET:ETH1;CAN:CAN1;PUBSUB:RadarObjects" into a list.
// =============================================================================
#pragma once

#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "CanConnector.h"
#include "EthernetConnector.h"
#include "PubSubConnector.h"

inline std::unique_ptr<IBusConnector> makeConnector(eBusType type)
{
    switch (type) {
    case eBusType::Ethernet: return std::make_unique<cEthernetConnector>();
    case eBusType::Can:      return std::make_unique<cCanConnector>();
    case eBusType::PubSub:   return std::make_unique<cPubSubConnector>();
    default:                 return nullptr;   // LIN, FlexRay: not written yet
    }
}

// "ETHERNET:ETH1;CAN:CAN1"  ->  { {Ethernet,"ETH1"}, {Can,"CAN1"} }
// Entries that cannot be read come back with eBusType::Unknown so the caller can report them.
inline std::vector<std::pair<eBusType, std::string>> parseChannelList(const std::string& text)
{
    std::vector<std::pair<eBusType, std::string>> out;
    std::stringstream ss(text);
    std::string item;
    while (std::getline(ss, item, ';')) {
        if (item.empty()) continue;
        const auto colon = item.find(':');
        if (colon == std::string::npos) { out.emplace_back(eBusType::Unknown, item); continue; }
        out.emplace_back(busTypeFromString(item.substr(0, colon)), item.substr(colon + 1));
    }
    return out;
}
