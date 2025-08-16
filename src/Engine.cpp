#include "Engine.h"
#include "Strategy.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <algorithm>

namespace Trading {

Engine::Engine() 
    : nextOrderId_(1), benchmarkStartTime_(0), benchmarkEndTime_(0), processedTicks_(0) {
}

Engine::~Engine() = default;

void Engine::submitOrder(const Order& order) {
    auto* orderBook = getOrCreateOrderBook(order.symbol);
    
    if (order.type == OrderType::MARKET) {
        // For market orders, match immediately
        Order marketOrder = order;
        marketOrder.id = nextOrderId_++;
        
        // Market orders get executed at best available price
        if (order.side == OrderSide::BUY && orderBook->getBestAsk() > 0) {
            marketOrder.price = orderBook->getBestAsk();
        } else if (order.side == OrderSide::SELL && orderBook->getBestBid() > 0) {
            marketOrder.price = orderBook->getBestBid();
        }
        
        orderBook->addOrder(marketOrder);
    } else {
        // Limit orders
        Order limitOrder = order;
        limitOrder.id = nextOrderId_++;
        orderBook->addOrder(limitOrder);
    }
    
    // Match orders after adding
    auto trades = orderBook->matchOrders();
    for (const auto& trade : trades) {
        onTrade(trade);
    }
}

bool Engine::cancelOrder(uint64_t orderId) {
    // Find the order in all order books
    for (auto& [symbol, orderBook] : orderBooks_) {
        if (orderBook->cancelOrder(orderId)) {
            return true;
        }
    }
    return false;
}

void Engine::processTick(const Tick& tick) {
    lastPrices_[tick.symbol] = tick.price;
    
    // Update unrealized PnL for all positions
    for (auto& [symbol, position] : positions_) {
        if (symbol == tick.symbol && position.quantity != 0) {
            position.unrealizedPnL = position.quantity * (tick.price - position.avgPrice);
        }
    }
    
    // Notify all strategies
    for (auto& strategy : strategies_) {
        if (strategy->isEnabled()) {
            strategy->onTick(tick);
        }
    }
    
    processedTicks_++;
}

double Engine::getLastPrice(const std::string& symbol) const {
    auto it = lastPrices_.find(symbol);
    return (it != lastPrices_.end()) ? it->second : 0.0;
}

void Engine::addStrategy(std::unique_ptr<Strategy> strategy) {
    strategy->setEngine(this);
    strategy->initialize();
    strategies_.push_back(std::move(strategy));
}

void Engine::removeStrategy(const std::string& strategyName) {
    strategies_.erase(
        std::remove_if(strategies_.begin(), strategies_.end(),
            [&strategyName](const std::unique_ptr<Strategy>& strategy) {
                return strategy->getName() == strategyName;
            }),
        strategies_.end());
}

Position Engine::getPosition(const std::string& symbol) const {
    auto it = positions_.find(symbol);
    if (it != positions_.end()) {
        return it->second;
    }
    return Position(symbol);
}

std::vector<Position> Engine::getAllPositions() const {
    std::vector<Position> result;
    result.reserve(positions_.size());
    
    for (const auto& [symbol, position] : positions_) {
        result.push_back(position);
    }
    
    return result;
}

double Engine::getTotalPnL() const {
    double totalPnL = 0.0;
    for (const auto& [symbol, position] : positions_) {
        totalPnL += position.realizedPnL + position.unrealizedPnL;
    }
    return totalPnL;
}

const PerformanceMetrics& Engine::getMetrics() const {
    return metrics_;
}

void Engine::resetMetrics() {
    metrics_.reset();
}

void Engine::exportTrades(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }
    
    file << "Timestamp,Symbol,BuyOrderId,SellOrderId,Price,Quantity\n";
    for (const auto& trade : trades_) {
        file << trade.timestamp << ","
             << trade.symbol << ","
             << trade.buyOrderId << ","
             << trade.sellOrderId << ","
             << trade.price << ","
             << trade.quantity << "\n";
    }
    
    std::cout << "Exported " << trades_.size() << " trades to " << filename << std::endl;
}

void Engine::exportEquityCurve(const std::string& filename) const {
    metrics_.exportToCSV(filename);
}

void Engine::printSummary() const {
    std::cout << "\n=== Trading Engine Summary ===\n";
    std::cout << "Total Trades: " << trades_.size() << "\n";
    std::cout << "Total PnL: $" << getTotalPnL() << "\n";
    std::cout << "Active Positions: " << positions_.size() << "\n";
    std::cout << "Active Strategies: " << strategies_.size() << "\n";
    
    if (benchmarkEndTime_ > benchmarkStartTime_) {
        std::cout << "Processing Rate: " << getProcessingRate() << " ticks/sec\n";
    }
    
    std::cout << "\n";
    metrics_.printSummary();
}

void Engine::startBenchmark() {
    benchmarkStartTime_ = getCurrentTimestamp();
    processedTicks_ = 0;
}

void Engine::endBenchmark() {
    benchmarkEndTime_ = getCurrentTimestamp();
}

double Engine::getProcessingRate() const {
    if (benchmarkEndTime_ <= benchmarkStartTime_ || processedTicks_ == 0) {
        return 0.0;
    }
    
    double elapsedSeconds = (benchmarkEndTime_ - benchmarkStartTime_) / 1000000.0; // Convert microseconds to seconds
    return processedTicks_ / elapsedSeconds;
}

OrderBook* Engine::getOrCreateOrderBook(const std::string& symbol) {
    auto it = orderBooks_.find(symbol);
    if (it == orderBooks_.end()) {
        auto orderBook = std::make_unique<OrderBook>(symbol);
        
        // Set callbacks
        orderBook->setTradeCallback([this](const Trade& trade) {
            this->onTrade(trade);
        });
        
        orderBook->setOrderUpdateCallback([this](const Order& order) {
            this->onOrderUpdate(order);
        });
        
        OrderBook* ptr = orderBook.get();
        orderBooks_[symbol] = std::move(orderBook);
        return ptr;
    }
    
    return it->second.get();
}

void Engine::onTrade(const Trade& trade) {
    trades_.push_back(trade);
    updatePosition(trade);
    updateMetrics(trade);
    
    // Notify strategies
    for (auto& strategy : strategies_) {
        if (strategy->isEnabled()) {
            strategy->onTrade(trade);
        }
    }
}

void Engine::onOrderUpdate(const Order& order) {
    // Notify strategies
    for (auto& strategy : strategies_) {
        if (strategy->isEnabled()) {
            strategy->onOrderUpdate(order);
        }
    }
}

void Engine::updatePosition(const Trade& trade) {
    auto& position = positions_[trade.symbol];
    
    // Determine which side we're on
    bool isBuyer = false; // This would need to be determined based on order tracking
    // For simplicity, we'll assume the trade affects position based on some logic
    
    // This is a simplified position update - in reality, you'd need to track
    // which orders belong to which strategies/accounts
    int64_t quantityChange = isBuyer ? (int64_t)trade.quantity : -(int64_t)trade.quantity;
    
    if (position.quantity == 0) {
        // Opening position
        position.quantity = quantityChange;
        position.avgPrice = trade.price;
    } else if ((position.quantity > 0 && quantityChange > 0) || 
               (position.quantity < 0 && quantityChange < 0)) {
        // Adding to position
        double totalValue = position.quantity * position.avgPrice + quantityChange * trade.price;
        position.quantity += quantityChange;
        position.avgPrice = totalValue / position.quantity;
    } else {
        // Reducing or closing position
        int64_t closingQuantity = std::min(std::abs(quantityChange), std::abs(position.quantity));
        double pnl = closingQuantity * (trade.price - position.avgPrice);
        
        if (position.quantity > 0) {
            position.realizedPnL += pnl;
        } else {
            position.realizedPnL -= pnl;
        }
        
        position.quantity += quantityChange;
        
        if (position.quantity == 0) {
            position.avgPrice = 0.0;
            position.unrealizedPnL = 0.0;
        }
    }
}

void Engine::updateMetrics(const Trade& trade) {
    // Update equity curve
    double currentEquity = getTotalPnL();
    metrics_.updateEquity(currentEquity, trade.timestamp);
    
    // This is simplified - in reality, you'd track PnL per trade more carefully
    metrics_.totalTrades++;
}

uint64_t Engine::getCurrentTimestamp() const {
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
}

} // namespace Trading