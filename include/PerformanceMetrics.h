#pragma once
#include <vector>
#include <string>

namespace Trading {

struct PerformanceMetrics {
    // Basic metrics
    double totalPnL;
    double realizedPnL;
    double unrealizedPnL;
    
    // Drawdown metrics
    double maxDrawdown;
    double currentDrawdown;
    double peakEquity;
    
    // Trade statistics
    uint64_t totalTrades;
    uint64_t winningTrades;
    uint64_t losingTrades;
    double avgWin;
    double avgLoss;
    double winRate;
    
    // Risk metrics
    double sharpeRatio;
    double volatility;
    double maxDailyLoss;
    
    // Equity curve
    std::vector<double> equityCurve;
    std::vector<uint64_t> timestamps;
    
    PerformanceMetrics();
    void reset();
    void updateEquity(double equity, uint64_t timestamp);
    void updateTrade(double pnl);
    void calculateRiskMetrics();
    void printSummary() const;
    void exportToCSV(const std::string& filename) const;
};

} // namespace Trading