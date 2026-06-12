#pragma once
#include "Models/Sample.h"
#include "Models/Order.h"
#include <string>
#include <vector>
#include <map>

struct MonitorSnapshot {
    std::vector<Model::Sample>              samples;
    std::map<Model::OrderStatus, int>       orderCounts;
    int                                     totalOrders = 0;
    bool                                    loaded = false;
};

class Monitor {
public:
    Monitor(const std::string& samplesPath, const std::string& ordersPath);
    MonitorSnapshot snapshot() const;

private:
    std::string m_samplesPath;
    std::string m_ordersPath;

    static std::vector<Model::Sample> loadSamples(const std::string& path);
    static std::vector<Model::Order>  loadOrders(const std::string& path);
    static Model::OrderStatus         parseStatus(const std::string& s);
};
