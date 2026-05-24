#ifndef CSV_LOADER_HPP
#define CSV_LOADER_HPP

#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <iostream>
#include <sstream>

    
    struct IP {
        unsigned char ip[4];
        std::string toString() const;
    };

    inline std::string IP::toString() const {
        return std::to_string(ip[0]) + "." +
        std::to_string(ip[1]) + "." + 
        std::to_string(ip[2]) + "." + 
        std::to_string(ip[3]);
    }

    inline IP createIP(const std::string& ipStr) {
    IP ip = {0,0,0,0};
    std::stringstream ss(ipStr);
    std::string segment;
    int i = 0;
    while (std::getline(ss, segment, '.') && i < 4) {
        try { ip.ip[i++] = (unsigned char)std::stoi(segment); } catch (...) {}
    }
    return ip;
    }


    
    struct FlowRecord {
        IP src_ip;
        IP dst_ip;
        int src_port;
        int dst_port;
        int packets;
        int packets_rev;
        int bytes;
        int bytes_rev;
        int time_first;
        int time_last;
        double duration;

        void print() const;
    };

    inline void FlowRecord::print() const {
        std::cout << src_ip.toString() << " " << src_port 
                  << " " << dst_ip.toString() << " " << dst_port << " " << packets << " " 
                  << packets_rev << " " << bytes << " " << bytes_rev << " " << time_first << " " << time_last << " " << duration << std::endl;
    }


    inline std::vector<FlowRecord> loadCSV(const std::string& filename) {
    std::vector<FlowRecord> data;
    std::ifstream file(filename);
    std::filesystem::path resolvedPath = filename;

    if (!file.is_open()) {
        std::filesystem::path fallbackPath = std::filesystem::path("data") / filename;
        file.open(fallbackPath);
        if (file.is_open()) {
            resolvedPath = fallbackPath;
        }
    }

    std::string line;

    size_t parsedRows = 0;
    size_t skippedRows = 0;

    while (std::getline(file, line)) { 
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string val;
        std::vector<std::string> row;
        while (std::getline(ss, val, ',')) row.push_back(val);

        if (row.size() <= 50) {
            ++skippedRows;
            continue;
        }

        try {
            FlowRecord r;
            r.dst_ip = createIP(row[3]);
            r.src_ip = createIP(row[2]);
            r.dst_port = std::stoi(row[10]);
            r.src_port = std::stoi(row[11]);
            r.packets = std::stoi(row[4]);
            r.packets_rev = std::stoi(row[5]);
            r.bytes = std::stoi(row[6]);
            r.bytes_rev = std::stoi(row[7]);
            r.time_first = std::stoi(row[8]);
            r.time_last = std::stoi(row[9]);
            r.duration = std::stod(row[50]);
            data.push_back(r);
            ++parsedRows;
        } catch (const std::exception&) {
            ++skippedRows;
        }
    }

    return data;
    }

#endif