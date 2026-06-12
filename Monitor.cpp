#include "Monitor.h"
#include "Repositories/JsonUtil.h"

Monitor::Monitor(const std::string& samplesPath, const std::string& ordersPath)
    : m_samplesPath(samplesPath), m_ordersPath(ordersPath) {}

MonitorSnapshot Monitor::snapshot() const {
    MonitorSnapshot snap;

    snap.samples = loadSamples(m_samplesPath);
    auto orders  = loadOrders(m_ordersPath);

    for (auto s : { Model::OrderStatus::RESERVED,
                    Model::OrderStatus::PRODUCING,
                    Model::OrderStatus::CONFIRMED,
                    Model::OrderStatus::RELEASE,
                    Model::OrderStatus::REJECTED })
        snap.orderCounts[s] = 0;

    for (const auto& o : orders) {
        ++snap.orderCounts[o.status];
        ++snap.totalOrders;
    }

    snap.loaded = !snap.samples.empty() || !orders.empty();
    return snap;
}

std::vector<Model::Sample> Monitor::loadSamples(const std::string& path) {
    std::string content = JsonUtil::readFile(path);
    if (content.empty()) return {};
    std::vector<Model::Sample> result;
    for (const auto& obj : JsonUtil::splitObjects(JsonUtil::extractArray(content, "samples"))) {
        Model::Sample s;
        s.sampleId           = JsonUtil::getString(obj, "sampleId");
        s.name               = JsonUtil::getString(obj, "name");
        s.unitProductionTime = JsonUtil::getInt(obj, "unitProductionTime");
        s.yield              = JsonUtil::getDouble(obj, "yield");
        s.stock              = JsonUtil::getInt(obj, "stock");
        result.push_back(s);
    }
    return result;
}

std::vector<Model::Order> Monitor::loadOrders(const std::string& path) {
    std::string content = JsonUtil::readFile(path);
    if (content.empty()) return {};
    std::vector<Model::Order> result;
    for (const auto& obj : JsonUtil::splitObjects(JsonUtil::extractArray(content, "orders"))) {
        Model::Order o;
        o.orderId  = JsonUtil::getString(obj, "orderId");
        o.sampleId = JsonUtil::getString(obj, "sampleId");
        o.quantity = JsonUtil::getInt(obj, "quantity");
        o.status   = parseStatus(JsonUtil::getString(obj, "status"));
        result.push_back(o);
    }
    return result;
}

Model::OrderStatus Monitor::parseStatus(const std::string& s) {
    if (s == "PRODUCING") return Model::OrderStatus::PRODUCING;
    if (s == "CONFIRMED") return Model::OrderStatus::CONFIRMED;
    if (s == "RELEASE")   return Model::OrderStatus::RELEASE;
    if (s == "REJECTED")  return Model::OrderStatus::REJECTED;
    return Model::OrderStatus::RESERVED;
}
