#pragma once
#include "Types.h"
#include <string>
#include <vector>
#include <fstream>

namespace Trading {

class CSVReader {
public:
    explicit CSVReader(const std::string& filename);
    ~CSVReader();
    
    bool isOpen() const;
    std::vector<Tick> readTicks();
    Tick readNextTick();
    bool hasMoreData() const;
    void reset();
    
    // Static utility methods
    static std::vector<std::string> parseLine(const std::string& line, char delimiter = ',');
    static uint64_t parseTimestamp(const std::string& timestampStr);
    static double parseDouble(const std::string& str);
    static uint64_t parseUint64(const std::string& str);
    
private:
    std::ifstream file_;
    std::string filename_;
    bool headerSkipped_;
    
    void skipHeader();
    Tick parseTick(const std::string& line);
};

} // namespace Trading