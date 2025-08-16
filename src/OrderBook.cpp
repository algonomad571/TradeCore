#include "OrderBook.h"
#include <algorithm>
#include <iostream>
#include <iomanip>

namespace Trading {

OrderBook::OrderBook(const std::string& symbol) : symbol_(symbol) {
    // Reserve space for better performance
    bids_.reserve(100);
    asks_.reserve(100);
}

void OrderBook::addOrder(const Order& order) {
    auto orderPtr = std::make_shared<Order>(order);
    orders_[order.id] = orderPtr;
    
    if (order.side == OrderSide::BUY) {
        insertOrder(bids_, order, false); // Descending for bids
    } else {
        insertOrder(asks_, order, true);  // Ascending for asks
    }
}

void OrderBook::insertOrder(std::vector<PriceLevel>& levels, const Order& order, bool ascending) {
    // Find the correct price level
    auto it = std::find_if(levels.begin(), levels.end(),
        [&order, ascending](const PriceLevel& level) {
            return ascending ? level.price > order.price : level.price < order.price;
        });
    
    if (it != levels.end() && it->price == order.price) {
        // Price level exists, add to existing level
        it->orders.push_back(orders_[order.id]);
        it->totalVolume += order.remainingQuantity;
    } else {
        // Create new price level
        PriceLevel newLevel(order.price);
        newLevel.orders.push_back(orders_[order.id]);
        newLevel.totalVolume = order.remainingQuantity;
        levels.insert(it, newLevel);
    }
}

bool OrderBook::cancelOrder(uint64_t orderId) {
    auto it = orders_.find(orderId);
    if (it == orders_.end()) {
        return false;
    }
    
    auto order = it->second;
    order->status = OrderStatus::CANCELLED;
    
    // Remove from price levels
    auto& levels = (order->side == OrderSide::BUY) ? bids_ : asks_;
    
    for (size_t i = 0; i < levels.size(); ++i) {
        if (levels[i].price == order->price) {
            auto& orders = levels[i].orders;
            orders.erase(std::remove_if(orders.begin(), orders.end(),
                [orderId](const std::weak_ptr<Order>& weakOrder) {
                    auto order = weakOrder.lock();
                    return !order || order->id == orderId;
                }), orders.end());
            
            levels[i].totalVolume -= order->remainingQuantity;
            removePriceLevelIfEmpty(levels, i);
            break;
        }
    }
    
    orders_.erase(it);
    
    if (orderUpdateCallback_) {
        orderUpdateCallback_(*order);
    }
    
    return true;
}

std::vector<Trade> OrderBook::matchOrders() {
    std::vector<Trade> trades;
    
    while (!bids_.empty() && !asks_.empty() && 
           bids_[0].price >= asks_[0].price) {
        
        auto& bestBid = bids_[0].orders[0];
        auto& bestAsk = asks_[0].orders[0];
        
        // Determine trade quantity and price
        uint64_t tradeQuantity = std::min(bestBid->remainingQuantity, 
                                         bestAsk->remainingQuantity);
        double tradePrice = bestAsk->price; // Price improvement for buyer
        
        // Create trade
        trades.emplace_back(bestBid->id, bestAsk->id, tradePrice, 
                           tradeQuantity, bestBid->timestamp, symbol_);
        
        // Update orders
        updateOrderQuantity(bestBid, tradeQuantity);
        updateOrderQuantity(bestAsk, tradeQuantity);
        
        // Update price levels
        bids_[0].totalVolume -= tradeQuantity;
        asks_[0].totalVolume -= tradeQuantity;
        
        // Remove filled orders
        if (bestBid->remainingQuantity == 0) {
            bids_[0].orders.erase(bids_[0].orders.begin());
            orders_.erase(bestBid->id);
        }
        
        if (bestAsk->remainingQuantity == 0) {
            asks_[0].orders.erase(asks_[0].orders.begin());
            orders_.erase(bestAsk->id);
        }
        
        // Remove empty price levels
        if (bids_[0].orders.empty()) {
            bids_.erase(bids_.begin());
        }
        if (asks_[0].orders.empty()) {
            asks_.erase(asks_.begin());
        }
        
        // Notify callbacks
        if (tradeCallback_) {
            tradeCallback_(trades.back());
        }
    }
    
    return trades;
}

void OrderBook::updateOrderQuantity(std::shared_ptr<Order> order, uint64_t filledQuantity) {
    order->remainingQuantity -= filledQuantity;
    
    if (order->remainingQuantity == 0) {
        order->status = OrderStatus::FILLED;
    } else {
        order->status = OrderStatus::PARTIALLY_FILLED;
    }
    
    if (orderUpdateCallback_) {
        orderUpdateCallback_(*order);
    }
}

void OrderBook::removePriceLevelIfEmpty(std::vector<PriceLevel>& levels, size_t index) {
    if (levels[index].orders.empty()) {
        levels.erase(levels.begin() + index);
    }
}

double OrderBook::getBestBid() const {
    return bids_.empty() ? 0.0 : bids_[0].price;
}

double OrderBook::getBestAsk() const {
    return asks_.empty() ? 0.0 : asks_[0].price;
}

double OrderBook::getSpread() const {
    if (bids_.empty() || asks_.empty()) {
        return 0.0;
    }
    return asks_[0].price - bids_[0].price;
}

uint64_t OrderBook::getBidVolume() const {
    return bids_.empty() ? 0 : bids_[0].totalVolume;
}

uint64_t OrderBook::getAskVolume() const {
    return asks_.empty() ? 0 : asks_[0].totalVolume;
}

size_t OrderBook::getTotalOrders() const {
    return orders_.size();
}

void OrderBook::printOrderBook(int levels) const {
    std::cout << "\n=== Order Book for " << symbol_ << " ===\n";
    std::cout << std::setw(10) << "Bid Size" << " | " 
              << std::setw(8) << "Bid" << " | "
              << std::setw(8) << "Ask" << " | "
              << std::setw(10) << "Ask Size" << "\n";
    std::cout << std::string(45, '-') << "\n";
    
    int maxLevels = std::min(levels, (int)std::max(bids_.size(), asks_.size()));
    
    for (int i = 0; i < maxLevels; ++i) {
        std::string bidSize = (i < (int)bids_.size()) ? std::to_string(bids_[i].totalVolume) : "";
        std::string bidPrice = (i < (int)bids_.size()) ? std::to_string(bids_[i].price) : "";
        std::string askPrice = (i < (int)asks_.size()) ? std::to_string(asks_[i].price) : "";
        std::string askSize = (i < (int)asks_.size()) ? std::to_string(asks_[i].totalVolume) : "";
        
        std::cout << std::setw(10) << bidSize << " | "
                  << std::setw(8) << bidPrice << " | "
                  << std::setw(8) << askPrice << " | "
                  << std::setw(10) << askSize << "\n";
    }
    
    std::cout << "Spread: " << getSpread() << "\n\n";
}

void OrderBook::setTradeCallback(std::function<void(const Trade&)> callback) {
    tradeCallback_ = callback;
}

void OrderBook::setOrderUpdateCallback(std::function<void(const Order&)> callback) {
    orderUpdateCallback_ = callback;
}

} // namespace Trading