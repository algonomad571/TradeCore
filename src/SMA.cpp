#include "SMA.h"
#include <iostream>
#include <numeric>

namespace Trading {

SMAStrategy::SMAStrategy(const std::string& symbol, int fastPeriod, int slowPeriod, uint64_t orderSize)
    : Strategy("SMA_" + symbol + "_" + std::to_string(fastPeriod) + "_" + std::to_string(slowPeriod)),
      symbol_(symbol), fastPeriod_(fastPeriod), slowPeriod_(slowPeriod), orderSize_(orderSize),
      fastSMA_(0.0), slowSMA_(0.0), fastSMAValid_(false), slowSMAValid_(false),
      inPosition_(false), lastCrossoverBullish_(false) {
}

void SMAStrategy::initialize() {
    std::cout << "Initializing SMA Strategy for " << symbol_ 
              << " (Fast: " << fastPeriod_ << ", Slow: " << slowPeriod_ << ")" << std::endl;
}

void SMAStrategy::onTick(const Tick& tick) {
    if (tick.symbol != symbol_) {
        return;
    }
    
    // Update price history
    prices_.push_back(tick.price);
    
    // Keep only the required number of prices
    if (prices_.size() > (size_t)slowPeriod_) {
        prices_.pop_front();
    }
    
    // Update SMAs
    updateSMAs();
    
    // Check for crossover signals
    if (fastSMAValid_ && slowSMAValid_) {
        checkCrossover(tick.price);
    }
}

void SMAStrategy::onTrade(const Trade& trade) {
    if (trade.symbol == symbol_) {
        std::cout << "[" << getName() << "] Trade executed: " 
                  << trade.quantity << " @ " << trade.price << std::endl;
    }
}

void SMAStrategy::onOrderUpdate(const Order& order) {
    if (order.symbol == symbol_) {
        std::cout << "[" << getName() << "] Order update: " 
                  << order.id << " status: " << (int)order.status << std::endl;
    }
}

void SMAStrategy::updateSMAs() {
    if (prices_.size() >= (size_t)fastPeriod_) {
        fastSMA_ = calculateSMA(fastPeriod_);
        fastSMAValid_ = true;
    }
    
    if (prices_.size() >= (size_t)slowPeriod_) {
        slowSMA_ = calculateSMA(slowPeriod_);
        slowSMAValid_ = true;
    }
}

double SMAStrategy::calculateSMA(int period) const {
    if (prices_.size() < (size_t)period) {
        return 0.0;
    }
    
    auto start = prices_.end() - period;
    auto end = prices_.end();
    
    double sum = std::accumulate(start, end, 0.0);
    return sum / period;
}

void SMAStrategy::checkCrossover(double currentPrice) {
    bool currentlyBullish = fastSMA_ > slowSMA_;
    
    // Check if crossover occurred
    if (currentlyBullish != lastCrossoverBullish_) {
        Position position = getPosition(symbol_);
        
        if (currentlyBullish && !inPosition_) {
            // Bullish crossover - buy signal
            std::cout << "[" << getName() << "] Bullish crossover detected. Buying " 
                      << orderSize_ << " shares at " << currentPrice << std::endl;
            
            submitMarketOrder(symbol_, OrderSide::BUY, orderSize_);
            inPosition_ = true;
            
        } else if (!currentlyBullish && inPosition_) {
            // Bearish crossover - sell signal
            std::cout << "[" << getName() << "] Bearish crossover detected. Selling " 
                      << orderSize_ << " shares at " << currentPrice << std::endl;
            
            submitMarketOrder(symbol_, OrderSide::SELL, orderSize_);
            inPosition_ = false;
        }
        
        lastCrossoverBullish_ = currentlyBullish;
    }
}

} // namespace Trading