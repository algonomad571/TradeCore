#include "CSVReader.h"
#include <iostream>
#include <sstream>
#include <algorithm>

namespace Trading {

CSVReader::CSVReader(const std::string& filename) 
    : filename_(filename), headerSkipped_(false) {
    file_.open(filename);
    if (!file_.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
    }
}

CSVReader::~CSVReader() {
    if (file_.is_open()) {
        file_.close();
    }
}

bool CSVReader::isOpen() const {
    return file_.is_open();
}

std::vector<Tick> CSVReader::readTicks() {
    std::vector<Tick> ticks;
    
    if (!isOpen()) {
        return ticks;
    }
    
    if (!headerSkipped_) {
        skipHeader();
    }
    
    std::string line;
    while (std::getline(file_, line)) {
        if (!line.empty()) {
            try {
                ticks.push_back(parseTick(line));
            } catch (const std::exception& e) {
                std::cerr << "Error parsing line: " << line << " - " << e.what() << std::endl;
            }
        }
    }
    
    return ticks;
}

Tick CSVReader::readNextTick() {
    if (!isOpen()) {
        throw std::runtime_error("File is not open");
    }
    
    if (!headerSkipped_) {
        skipHeader();
    }
    
    std::string line;
    if (std::getline(file_, line) && !line.empty()) {
        return parseTick(line);
    }
    
    throw std::runtime_error("No more data available");
}

bool CSVReader::hasMoreData() const {
    return file_.good() && !file_.eof();
}

void CSVReader::reset() {
    if (file_.is_open()) {
        file_.clear();
        file_.seekg(0, std::ios::beg);
        headerSkipped_ = false;
    }
}

void CSVReader::skipHeader() {
    if (file_.is_open()) {
        std::string header;
        std::getline(file_, header);
        headerSkipped_ = true;
    }
}

Tick CSVReader::parseTick(const std::string& line) {
    auto fields = parseLine(line);
    
    if (fields.size() < 4) {
        throw std::runtime_error("Invalid CSV format - expected at least 4 fields");
    }
    
    // Expected format: timestamp,symbol,price,volume
    uint64_t timestamp = parseTimestamp(fields[0]);
    std::string symbol = fields[1];
    double price = parseDouble(fields[2]);
    uint64_t volume = parseUint64(fields[3]);
    
    return Tick(timestamp, price, volume, symbol);
}

std::vector<std::string> CSVReader::parseLine(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    
    while (std::getline(ss, field, delimiter)) {
        // Trim whitespace
        field.erase(0, field.find_first_not_of(" \t\r\n"));
        field.erase(field.find_last_not_of(" \t\r\n") + 1);
        fields.push_back(field);
    }
    
    return fields;
}

uint64_t CSVReader::parseTimestamp(const std::string& timestampStr) {
    // Simple timestamp parsing - assumes microseconds since epoch
    // In practice, you might need more sophisticated parsing for different formats
    return parseUint64(timestampStr);
}

double CSVReader::parseDouble(const std::string& str) {
    try {
        return std::stod(str);
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to parse double: " + str);
    }
}

uint64_t CSVReader::parseUint64(const std::string& str) {
    try {
        return std::stoull(str);
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to parse uint64: " + str);
    }
}

} // namespace Trading