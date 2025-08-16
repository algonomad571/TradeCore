#include "Strategy.h"
#include "Engine.h"
#include <chrono>

namespace Trading {

Strategy::Strategy(const std::string& name) 
    : name_(name), enabled_(true), engine_(nullptr), nextOrderId_(1) {
}

void Strategy::submitOrder(const Order& order) {
    if (engine_) {
        engine_->submitOrder(order);
    }
}

void Strategy::submitMarketOrder(const std::string& symbol, OrderSide side, uint64_t quantity) {
    Order order(generateOrderId(), getCurrentTimestamp(), 0.0, quantity, side, OrderType::MARKET, symbol);
    submitOrder(order);
}

void Strategy::submitLimitOrder(const std::string& symbol, OrderSide side, uint64_t quantity, double price) {
    Order order(generateOrderId(), getCurrentTimestamp(), price, quantity, side, OrderType::LIMIT, symbol);
    submitOrder(order);
}

Position Strategy::getPosition(const std::string& symbol) const {
    if (engine_) {
        return engine_->getPosition(symbol);
    }
    return Position(symbol);
}

double Strategy::getLastPrice(const std::string& symbol) const {
    if (engine_) {
        return engine_->getLastPrice(symbol);
    }
    return 0.0;
}

uint64_t Strategy::generateOrderId() {
    return nextOrderId_++;
}

uint64_t Strategy::getCurrentTimestamp() const {
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
}

} // namespace Trading