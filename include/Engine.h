#pragma once
#include "Types.h"
#include "OrderBook.h"
#include "PerformanceMetrics.h"
#include <unordered_map>
#include <memory>
#include <vector>
#include <functional>

namespace Trading {

class Strategy; // Forward declaration

class Engine {
public:
    Engine();
    ~Engine();
    
    // Order management
    void submitOrder(const Order& order);
    bool cancelOrder(uint64_t orderId);
    
    // Market data
    void processTick(const Tick& tick);
    double getLastPrice(const std::string& symbol) const;
    
    // Strategy management
    void addStrategy(std::unique_ptr<Strategy> strategy);
    void removeStrategy(const std::string& strategyName);
    
    // Position management
    Position getPosition(const std::string& symbol) const;
    std::vector<Position> getAllPositions() const;
    double getTotalPnL() const;
    
    // Performance metrics
    const PerformanceMetrics& getMetrics() const;
    void resetMetrics();
    
    // Reporting
    void exportTrades(const std::string& filename) const;
    void exportEquityCurve(const std::string& filename) const;
    void printSummary() const;
    
    // Benchmarking
    void startBenchmark();
    void endBenchmark();
    double getProcessingRate() const; // ticks/second
    
private:
    // Order books per symbol
    std::unordered_map<std::string, std::unique_ptr<OrderBook>> orderBooks_;
    
    // Strategies
    std::vector<std::unique_ptr<Strategy>> strategies_;
    
    // Positions
    std::unordered_map<std::string, Position> positions_;
    
    // Trade history
    std::vector<Trade> trades_;
    
    // Last prices
    std::unordered_map<std::string, double> lastPrices_;
    
    // Performance tracking
    PerformanceMetrics metrics_;
    
    // Benchmarking
    uint64_t benchmarkStartTime_;
    uint64_t benchmarkEndTime_;
    uint64_t processedTicks_;
    
    // Order ID generation
    uint64_t nextOrderId_;
    
    // Callbacks
    void onTrade(const Trade& trade);
    void onOrderUpdate(const Order& order);
    
    // Helper methods
    OrderBook* getOrCreateOrderBook(const std::string& symbol);
    void updatePosition(const Trade& trade);
    void updateMetrics(const Trade& trade);
    uint64_t getCurrentTimestamp() const;
};

} // namespace Trading