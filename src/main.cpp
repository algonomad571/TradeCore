#include "Engine.h"
#include "SMA.h"
#include "VWAP.h"
#include "CSVReader.h"
#include <iostream>
#include <memory>
#include <chrono>
#include <thread>

using namespace Trading;

void runBacktest(const std::string& dataFile) {
    std::cout << "Starting Mini Backtester & Trading Engine\n";
    std::cout << "========================================\n\n";
    
    // Create trading engine
    Engine engine;
    
    // Add strategies
    auto smaStrategy = std::make_unique<SMAStrategy>("AAPL", 10, 30, 100);
    auto vwapStrategy = std::make_unique<VWAPStrategy>("AAPL", 500, 60000, 50); // 60 second window
    
    engine.addStrategy(std::move(smaStrategy));
    engine.addStrategy(std::move(vwapStrategy));
    
    // Load historical data
    CSVReader reader(dataFile);
    if (!reader.isOpen()) {
        std::cerr << "Failed to open data file: " << dataFile << std::endl;
        return;
    }
    
    std::cout << "Loading historical data from: " << dataFile << std::endl;
    auto ticks = reader.readTicks();
    std::cout << "Loaded " << ticks.size() << " ticks\n\n";
    
    if (ticks.empty()) {
        std::cerr << "No data loaded. Please check the CSV file format." << std::endl;
        return;
    }
    
    // Start benchmark
    engine.startBenchmark();
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Process ticks
    std::cout << "Processing market data...\n";
    for (const auto& tick : ticks) {
        engine.processTick(tick);
        
        // Optional: Add small delay to simulate real-time processing
        // std::this_thread::sleep_for(std::chrono::microseconds(1));
    }
    
    // End benchmark
    engine.endBenchmark();
    auto endTime = std::chrono::high_resolution_clock::now();
    
    // Calculate processing time
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "\nBacktest completed in " << duration.count() << " ms\n";
    std::cout << "Processing rate: " << engine.getProcessingRate() << " ticks/second\n\n";
    
    // Print results
    engine.printSummary();
    
    // Export results
    engine.exportTrades("trades.csv");
    engine.exportEquityCurve("equity_curve.csv");
    
    std::cout << "\nResults exported to trades.csv and equity_curve.csv\n";
}

void generateSampleData() {
    std::cout << "Generating sample market data...\n";
    
    std::ofstream file("data/sample_data.csv");
    if (!file.is_open()) {
        std::cerr << "Failed to create sample data file" << std::endl;
        return;
    }
    
    // Write header
    file << "timestamp,symbol,price,volume\n";
    
    // Generate sample tick data
    uint64_t timestamp = 1640995200000000; // Start timestamp (microseconds)
    double price = 150.0;
    std::string symbol = "AAPL";
    
    // Generate 10000 ticks with random walk
    for (int i = 0; i < 10000; ++i) {
        // Simple random walk
        double change = ((rand() % 200) - 100) / 10000.0; // -0.01 to +0.01
        price += change;
        price = std::max(price, 100.0); // Floor price
        
        uint64_t volume = 100 + (rand() % 1000); // Random volume 100-1100
        
        file << timestamp << "," << symbol << "," << price << "," << volume << "\n";
        
        timestamp += 1000; // 1ms intervals
    }
    
    std::cout << "Sample data generated: data/sample_data.csv\n";
}

int main(int argc, char* argv[]) {
    std::string dataFile = "data/sample_data.csv";
    
    // Parse command line arguments
    if (argc > 1) {
        dataFile = argv[1];
    }
    
    // Check if data file exists, if not generate sample data
    std::ifstream testFile(dataFile);
    if (!testFile.is_open()) {
        std::cout << "Data file not found. Generating sample data...\n\n";
        
        // Create data directory if it doesn't exist
        system("mkdir -p data");
        
        generateSampleData();
        std::cout << std::endl;
    }
    testFile.close();
    
    // Run the backtest
    try {
        runBacktest(dataFile);
    } catch (const std::exception& e) {
        std::cerr << "Error during backtest: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}