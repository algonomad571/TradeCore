#pragma once
#include "Types.h"
#include <string>
#include <memory>

namespace Trading {

class Engine; // Forward declaration

class Strategy {
public:
    explicit Strategy(const std::string& name);
    virtual ~Strategy() = default;
    
    // Core strategy interface
    virtual void onTick(const Tick& tick) = 0;
    virtual void onTrade(const Trade& trade) = 0;
    virtual void onOrderUpdate(const Order& order) = 0;
    
    // Strategy lifecycle
    virtual void initialize() {}
    virtual void finalize() {}
    
    // Getters
    const std::string& getName() const { return name_; }
    bool isEnabled() const { return enabled_; }
    
    // Control
    void setEnabled(bool enabled) { enabled_ = enabled; }
    void setEngine(Engine* engine) { engine_ = engine; }
    
protected:
    // Helper methods for strategies
    void submitOrder(const Order& order);
    void submitMarketOrder(const std::string& symbol, OrderSide side, uint64_t quantity);
    void submitLimitOrder(const std::string& symbol, OrderSide side, uint64_t quantity, double price);
    
    Position getPosition(const std::string& symbol) const;
    double getLastPrice(const std::string& symbol) const;
    
    uint64_t generateOrderId();
    uint64_t getCurrentTimestamp() const;
    
private:
    std::string name_;
    bool enabled_;
    Engine* engine_;
    uint64_t nextOrderId_;
};

} // namespace Trading