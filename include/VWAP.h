#pragma once
#include "Strategy.h"
#include <deque>

namespace Trading {

class VWAPStrategy : public Strategy {
public:
    VWAPStrategy(const std::string& symbol, uint64_t targetQuantity, 
                 uint64_t timeWindow, uint64_t maxSliceSize);
    
    void onTick(const Tick& tick) override;
    void onTrade(const Trade& trade) override;
    void onOrderUpdate(const Order& order) override;
    
    void initialize() override;
    
private:
    std::string symbol_;
    uint64_t targetQuantity_;
    uint64_t remainingQuantity_;
    uint64_t timeWindow_;
    uint64_t maxSliceSize_;
    
    // VWAP calculation
    struct VWAPData {
        uint64_t timestamp;
        double price;
        uint64_t volume;
        double cumulativeVolume;
        double cumulativePriceVolume;
    };
    
    std::deque<VWAPData> vwapWindow_;
    double currentVWAP_;
    
    // Execution state
    uint64_t startTime_;
    uint64_t lastOrderTime_;
    bool executionStarted_;
    OrderSide executionSide_;
    
    // Outstanding orders
    std::unordered_map<uint64_t, uint64_t> pendingOrders_;
    
    // Helper methods
    void updateVWAP(const Tick& tick);
    void executeSlice();
    uint64_t calculateSliceSize() const;
    bool shouldExecuteSlice() const;
    void cleanupOldData(uint64_t currentTime);
};

} // namespace Trading