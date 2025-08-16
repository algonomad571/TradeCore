#pragma once
#include "Types.h"
#include <vector>
#include <map>
#include <memory>
#include <functional>

namespace Trading {

class OrderBook {
public:
    explicit OrderBook(const std::string& symbol);
    
    // Core functionality
    void addOrder(const Order& order);
    bool cancelOrder(uint64_t orderId);
    std::vector<Trade> matchOrders();
    
    // Market data
    double getBestBid() const;
    double getBestAsk() const;
    double getSpread() const;
    uint64_t getBidVolume() const;
    uint64_t getAskVolume() const;
    
    // Statistics
    size_t getTotalOrders() const;
    void printOrderBook(int levels = 5) const;
    
    // Callbacks
    void setTradeCallback(std::function<void(const Trade&)> callback);
    void setOrderUpdateCallback(std::function<void(const Order&)> callback);

private:
    struct PriceLevel {
        double price;
        std::vector<std::shared_ptr<Order>> orders;
        uint64_t totalVolume;
        
        PriceLevel(double p) : price(p), totalVolume(0) {}
    };
    
    std::string symbol_;
    
    // Buy orders (bids) - sorted descending by price
    std::vector<PriceLevel> bids_;
    
    // Sell orders (asks) - sorted ascending by price
    std::vector<PriceLevel> asks_;
    
    // Order lookup
    std::map<uint64_t, std::shared_ptr<Order>> orders_;
    
    // Callbacks
    std::function<void(const Trade&)> tradeCallback_;
    std::function<void(const Order&)> orderUpdateCallback_;
    
    // Helper methods
    void insertOrder(std::vector<PriceLevel>& levels, const Order& order, bool ascending);
    std::vector<Trade> matchMarketOrder(const Order& order);
    std::vector<Trade> matchLimitOrder(const Order& order);
    void removePriceLevelIfEmpty(std::vector<PriceLevel>& levels, size_t index);
    void updateOrderQuantity(std::shared_ptr<Order> order, uint64_t filledQuantity);
};

} // namespace Trading