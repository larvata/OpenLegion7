#pragma once
#include "networks.hpp"
#include "reference.hpp"

inline void check_networks(Reference& trace, const legion::NetworkTables& tables, unsigned address) {
    trace.check(tables.current, 4, "current network");
    const auto& nets = tables.networks;
    for (auto field : {&legion::Network::field_550c90, &legion::Network::field_550dc0,
                       &legion::Network::field_550e40, &legion::Network::field_550d90,
                       &legion::Network::field_550d60, &legion::Network::hidden,
                       &legion::Network::field_5921b0})
        for (const auto& net : nets) trace.check(net.*field, 4, "network config");
    for (const auto& net : nets)
        for (auto size : net.sizes) trace.check(size, 4, "layer width");
    unsigned base = address;
    for (const auto& net : nets) {
        for (int i = 0; i < 3; ++i)
            trace.check(i <= net.hidden ? base + net.weight_start[i] * 4 : 0, 4, "weight pointer");
        base += (net.weights.size() + net.nodes.size()) * 4;
    }
    base = address;
    for (const auto& net : nets) {
        base += net.weights.size() * 4;
        for (int i = 0; i < 4; ++i)
            trace.check(i <= net.hidden + 1 ? base + net.node_start[i] * 4 : 0, 4, "node pointer");
        base += net.nodes.size() * 4;
    }
    trace.bytes(tables.exptab.bytes, "exptab");
    for (const auto& net : nets) {
        for (auto weight : net.weights) trace.check(weight, 4, "weight");
        for (auto node : net.nodes) trace.check(node, 4, "node");
    }
}
