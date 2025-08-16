#pragma once
#include "Strategy.h"
#include <deque>
#include <unordered_map>

namespace Trading {

class SMAStrategy : public Strategy {
public:
    SMAStrategy(const std::string& symbol, int fastPeriod, int slowPeriod, uint64_t orderSize);
    
    void onTick(const Tick& tick) override;
    void onTrade(const Trade& trade) override;
    void onOrderUpdate(const Order& order) override;
    
    void initialize() override;
    
private:
    std::string symbol_;
    int fastPeriod_;
    int slowPeriod_;
    uint64_t orderSize_;
    
    // Price history
    std::deque<double> prices_;
    
    // SMA values
    double fastSMA_;
    double slowSMA_;
    bool fastSMAValid_;
    bool slowSMAValid_;
    
    // State tracking
    bool inPosition_;
    bool lastCrossoverBullish_;
    
    // Helper methods
    void updateSMAs();
    double calculateSMA(int period) const;
    void checkCrossover(double currentPrice);
};

} // namespace Trading