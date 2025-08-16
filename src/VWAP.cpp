#include "VWAP.h"
#include <iostream>
#include <algorithm>

namespace Trading {

VWAPStrategy::VWAPStrategy(const std::string& symbol, uint64_t targetQuantity, 
                           uint64_t timeWindow, uint64_t maxSliceSize)
    : Strategy("VWAP_" + symbol + "_" + std::to_string(targetQuantity)),
      symbol_(symbol), targetQuantity_(targetQuantity), remainingQuantity_(targetQuantity),
      timeWindow_(timeWindow), maxSliceSize_(maxSliceSize), currentVWAP_(0.0),
      startTime_(0), lastOrderTime_(0), executionStarted_(false), executionSide_(OrderSide::BUY) {
}

void VWAPStrategy::initialize() {
    std::cout << "Initializing VWAP Strategy for " << symbol_ 
              << " (Target: " << targetQuantity_ << ", Window: " << timeWindow_ << "ms)" << std::endl;
}

void VWAPStrategy::onTick(const Tick& tick) {
    if (tick.symbol != symbol_) {
        return;
    }
    
    // Update VWAP calculation
    updateVWAP(tick);
    
    // Start execution if not started
    if (!executionStarted_ && remainingQuantity_ > 0) {
        executionStarted_ = true;
        startTime_ = tick.timestamp;
        std::cout << "[" << getName() << "] Starting VWAP execution at " << tick.price << std::endl;
    }
    
    // Execute slice if conditions are met
    if (executionStarted_ && shouldExecuteSlice()) {
        executeSlice();
    }
    
    // Clean up old data
    cleanupOldData(tick.timestamp);
}

void VWAPStrategy::onTrade(const Trade& trade) {
    if (trade.symbol == symbol_) {
        // Check if this trade is from our orders
        auto it = pendingOrders_.find(trade.buyOrderId);
        if (it == pendingOrders_.end()) {
            it = pendingOrders_.find(trade.sellOrderId);
        }
        
        if (it != pendingOrders_.end()) {
            remainingQuantity_ -= trade.quantity;
            pendingOrders_.erase(it);
            
            std::cout << "[" << getName() << "] VWAP slice executed: " 
                      << trade.quantity << " @ " << trade.price 
                      << " (Remaining: " << remainingQuantity_ << ")" << std::endl;
            
            if (remainingQuantity_ == 0) {
                std::cout << "[" << getName() << "] VWAP execution completed!" << std::endl;
            }
        }
    }
}

void VWAPStrategy::onOrderUpdate(const Order& order) {
    // Track order updates for our pending orders
    if (order.symbol == symbol_ && pendingOrders_.count(order.id) > 0) {
        if (order.status == OrderStatus::CANCELLED || order.status == OrderStatus::FILLED) {
            pendingOrders_.erase(order.id);
        }
    }
}

void VWAPStrategy::updateVWAP(const Tick& tick) {
    // Add new data point
    VWAPData data;
    data.timestamp = tick.timestamp;
    data.price = tick.price;
    data.volume = tick.volume;
    
    if (vwapWindow_.empty()) {
        data.cumulativeVolume = tick.volume;
        data.cumulativePriceVolume = tick.price * tick.volume;
    } else {
        const auto& last = vwapWindow_.back();
        data.cumulativeVolume = last.cumulativeVolume + tick.volume;
        data.cumulativePriceVolume = last.cumulativePriceVolume + (tick.price * tick.volume);
    }
    
    vwapWindow_.push_back(data);
    
    // Calculate current VWAP
    if (data.cumulativeVolume > 0) {
        currentVWAP_ = data.cumulativePriceVolume / data.cumulativeVolume;
    }
}

void VWAPStrategy::executeSlice() {
    if (remainingQuantity_ == 0) {
        return;
    }
    
    uint64_t sliceSize = calculateSliceSize();
    if (sliceSize == 0) {
        return;
    }
    
    // Submit limit order at current VWAP
    uint64_t orderId = generateOrderId();
    submitLimitOrder(symbol_, executionSide_, sliceSize, currentVWAP_);
    
    pendingOrders_[orderId] = sliceSize;
    lastOrderTime_ = getCurrentTimestamp();
    
    std::cout << "[" << getName() << "] Submitted VWAP slice: " 
              << sliceSize << " @ " << currentVWAP_ << std::endl;
}

uint64_t VWAPStrategy::calculateSliceSize() const {
    if (remainingQuantity_ == 0) {
        return 0;
    }
    
    // Calculate time-based slice size
    uint64_t currentTime = getCurrentTimestamp();
    uint64_t elapsedTime = currentTime - startTime_;
    uint64_t remainingTime = (timeWindow_ > elapsedTime) ? (timeWindow_ - elapsedTime) : 1;
    
    // Simple time-weighted slicing
    uint64_t timeBasedSlice = remainingQuantity_ * 1000 / remainingTime; // Adjust for milliseconds
    
    // Apply maximum slice size limit
    uint64_t sliceSize = std::min({timeBasedSlice, maxSliceSize_, remainingQuantity_});
    
    return std::max(sliceSize, (uint64_t)1); // Minimum slice size of 1
}

bool VWAPStrategy::shouldExecuteSlice() const {
    if (remainingQuantity_ == 0 || pendingOrders_.size() > 3) { // Limit concurrent orders
        return false;
    }
    
    uint64_t currentTime = getCurrentTimestamp();
    uint64_t timeSinceLastOrder = currentTime - lastOrderTime_;
    
    // Execute slice every 100ms or if no orders pending
    return (timeSinceLastOrder > 100000) || pendingOrders_.empty(); // 100ms in microseconds
}

void VWAPStrategy::cleanupOldData(uint64_t currentTime) {
    // Remove data older than time window
    while (!vwapWindow_.empty() && 
           (currentTime - vwapWindow_.front().timestamp) > timeWindow_ * 1000) { // Convert ms to microseconds
        vwapWindow_.pop_front();
    }
    
    // Recalculate cumulative values after cleanup
    if (!vwapWindow_.empty()) {
        double cumulativeVolume = 0;
        double cumulativePriceVolume = 0;
        
        for (auto& data : vwapWindow_) {
            cumulativeVolume += data.volume;
            cumulativePriceVolume += data.price * data.volume;
            data.cumulativeVolume = cumulativeVolume;
            data.cumulativePriceVolume = cumulativePriceVolume;
        }
        
        if (cumulativeVolume > 0) {
            currentVWAP_ = cumulativePriceVolume / cumulativeVolume;
        }
    }
}

} // namespace Trading