#include "PerformanceMetrics.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <cmath>

namespace Trading {

PerformanceMetrics::PerformanceMetrics() {
    reset();
}

void PerformanceMetrics::reset() {
    totalPnL = 0.0;
    realizedPnL = 0.0;
    unrealizedPnL = 0.0;
    maxDrawdown = 0.0;
    currentDrawdown = 0.0;
    peakEquity = 0.0;
    totalTrades = 0;
    winningTrades = 0;
    losingTrades = 0;
    avgWin = 0.0;
    avgLoss = 0.0;
    winRate = 0.0;
    sharpeRatio = 0.0;
    volatility = 0.0;
    maxDailyLoss = 0.0;
    
    equityCurve.clear();
    timestamps.clear();
}

void PerformanceMetrics::updateEquity(double equity, uint64_t timestamp) {
    equityCurve.push_back(equity);
    timestamps.push_back(timestamp);
    
    totalPnL = equity;
    
    // Update peak and drawdown
    if (equity > peakEquity) {
        peakEquity = equity;
        currentDrawdown = 0.0;
    } else {
        currentDrawdown = peakEquity - equity;
        maxDrawdown = std::max(maxDrawdown, currentDrawdown);
    }
}

void PerformanceMetrics::updateTrade(double pnl) {
    totalTrades++;
    
    if (pnl > 0) {
        winningTrades++;
        avgWin = (avgWin * (winningTrades - 1) + pnl) / winningTrades;
    } else if (pnl < 0) {
        losingTrades++;
        avgLoss = (avgLoss * (losingTrades - 1) + pnl) / losingTrades;
    }
    
    if (totalTrades > 0) {
        winRate = static_cast<double>(winningTrades) / totalTrades;
    }
}

void PerformanceMetrics::calculateRiskMetrics() {
    if (equityCurve.size() < 2) {
        return;
    }
    
    // Calculate returns
    std::vector<double> returns;
    returns.reserve(equityCurve.size() - 1);
    
    for (size_t i = 1; i < equityCurve.size(); ++i) {
        if (equityCurve[i-1] != 0) {
            double ret = (equityCurve[i] - equityCurve[i-1]) / std::abs(equityCurve[i-1]);
            returns.push_back(ret);
        }
    }
    
    if (returns.empty()) {
        return;
    }
    
    // Calculate mean return
    double meanReturn = 0.0;
    for (double ret : returns) {
        meanReturn += ret;
    }
    meanReturn /= returns.size();
    
    // Calculate volatility (standard deviation of returns)
    double variance = 0.0;
    for (double ret : returns) {
        variance += (ret - meanReturn) * (ret - meanReturn);
    }
    variance /= returns.size();
    volatility = std::sqrt(variance);
    
    // Calculate Sharpe ratio (assuming risk-free rate = 0)
    if (volatility > 0) {
        sharpeRatio = meanReturn / volatility;
    }
    
    // Calculate maximum daily loss
    maxDailyLoss = *std::min_element(returns.begin(), returns.end());
}

void PerformanceMetrics::printSummary() const {
    std::cout << "\n=== Performance Metrics ===\n";
    std::cout << std::fixed << std::setprecision(2);
    
    std::cout << "Total PnL: $" << totalPnL << "\n";
    std::cout << "Realized PnL: $" << realizedPnL << "\n";
    std::cout << "Unrealized PnL: $" << unrealizedPnL << "\n";
    std::cout << "Max Drawdown: $" << maxDrawdown << "\n";
    std::cout << "Current Drawdown: $" << currentDrawdown << "\n";
    
    std::cout << "\nTrade Statistics:\n";
    std::cout << "Total Trades: " << totalTrades << "\n";
    std::cout << "Winning Trades: " << winningTrades << "\n";
    std::cout << "Losing Trades: " << losingTrades << "\n";
    std::cout << "Win Rate: " << (winRate * 100) << "%\n";
    
    if (winningTrades > 0) {
        std::cout << "Average Win: $" << avgWin << "\n";
    }
    if (losingTrades > 0) {
        std::cout << "Average Loss: $" << avgLoss << "\n";
    }
    
    std::cout << "\nRisk Metrics:\n";
    std::cout << std::setprecision(4);
    std::cout << "Sharpe Ratio: " << sharpeRatio << "\n";
    std::cout << "Volatility: " << (volatility * 100) << "%\n";
    std::cout << "Max Daily Loss: " << (maxDailyLoss * 100) << "%\n";
    
    std::cout << std::endl;
}

void PerformanceMetrics::exportToCSV(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }
    
    file << "Timestamp,Equity\n";
    for (size_t i = 0; i < equityCurve.size() && i < timestamps.size(); ++i) {
        file << timestamps[i] << "," << equityCurve[i] << "\n";
    }
    
    std::cout << "Exported equity curve to " << filename << std::endl;
}

} // namespace Trading