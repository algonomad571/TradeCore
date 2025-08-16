#pragma once
#include <cstdint>
#include <string>

namespace Trading {

enum class OrderSide : uint8_t {
    BUY = 0,
    SELL = 1
};

enum class OrderType : uint8_t {
    LIMIT = 0,
    MARKET = 1
};

enum class OrderStatus : uint8_t {
    PENDING = 0,
    FILLED = 1,
    PARTIALLY_FILLED = 2,
    CANCELLED = 3
};

struct Order {
    uint64_t id;
    uint64_t timestamp;
    double price;
    uint64_t quantity;
    uint64_t remainingQuantity;
    OrderSide side;
    OrderType type;
    OrderStatus status;
    std::string symbol;
    
    Order(uint64_t id, uint64_t timestamp, double price, uint64_t quantity,
          OrderSide side, OrderType type, const std::string& symbol)
        : id(id), timestamp(timestamp), price(price), quantity(quantity),
          remainingQuantity(quantity), side(side), type(type), 
          status(OrderStatus::PENDING), symbol(symbol) {}
};

struct Trade {
    uint64_t buyOrderId;
    uint64_t sellOrderId;
    double price;
    uint64_t quantity;
    uint64_t timestamp;
    std::string symbol;
    
    Trade(uint64_t buyOrderId, uint64_t sellOrderId, double price,
          uint64_t quantity, uint64_t timestamp, const std::string& symbol)
        : buyOrderId(buyOrderId), sellOrderId(sellOrderId), price(price),
          quantity(quantity), timestamp(timestamp), symbol(symbol) {}
};

struct Tick {
    uint64_t timestamp;
    double price;
    uint64_t volume;
    std::string symbol;
    
    Tick(uint64_t timestamp, double price, uint64_t volume, const std::string& symbol)
        : timestamp(timestamp), price(price), volume(volume), symbol(symbol) {}
};

struct Position {
    std::string symbol;
    int64_t quantity;
    double avgPrice;
    double realizedPnL;
    double unrealizedPnL;
    
    Position(const std::string& symbol) 
        : symbol(symbol), quantity(0), avgPrice(0.0), realizedPnL(0.0), unrealizedPnL(0.0) {}
};

} // namespace Trading