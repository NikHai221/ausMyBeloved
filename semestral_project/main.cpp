#include <libds/mm/system_memory_manager.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include "data_frame.hpp"
#include "csv_loader.hpp"

bool predTrue(const FlowRecord&) {
    return true;
}

void procPrint(FlowRecord& r) {
    r.print();
}

template <typename Collection>
auto procInsertInto(Collection& out) {
    return [&](FlowRecord& r) { out.push_back(r); };
}

void printFiltered(DataFrame<FlowRecord>& filtered, UniProc& engine) {
    engine.execute(filtered.begin(), filtered.end(), predTrue, procPrint);
}

bool matchWithMask(const IP& addr, const IP& target, int mask) {
if (mask <= 0) return true;
if (mask > 32) mask = 32;
int fullOctets = mask / 8;
int remainingBits = mask % 8;

for (int i = 0; i < fullOctets; ++i) {
    if (addr.ip[i] != target.ip[i]) return false;
}
if (remainingBits > 0 && fullOctets < 4) {
    unsigned char bitmask = 0xFF << (8 - remainingBits);
    return (addr.ip[fullOctets] & bitmask) == (target.ip[fullOctets] & bitmask);
}
    return true;
}


int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Wrong file input";
        return 1;
    }
    std::vector<FlowRecord> rawData;
    rawData = loadCSV(argv[1]);

    if (rawData.empty()) {
        std::cerr << "Program ends, wrong imput of file.\n";
        return 1;
    }
    DataFrame<FlowRecord> mainDF(std::move(rawData));
    UniProc engine;

    auto readIntValue = [](const std::string& prompt, int& value) {
        while (true) {
            std::cout << prompt;
            std::string line;
            if (!std::getline(std::cin, line)) {
                return false;
            }

            std::istringstream iss(line);
            if ((iss >> value) && (iss >> std::ws).eof()) {
                return true;
            }

            std::cout << "Invalid value ! \n";
        }
    };

    auto readLongRange = [](const std::string& prompt, long& minV, long& maxV) {
        while (true) {
            std::cout << prompt;
            std::string line;
            if (!std::getline(std::cin, line)) {
                return false;
            }

            for (char& c : line) {
                if (c == ',' || c == ';' || c == '-') {
                    c = ' ';
                }
            }

            std::istringstream iss(line);
            if ((iss >> minV >> maxV) && (iss >> std::ws).eof()) {
                if (minV > maxV) {
                    std::swap(minV, maxV);
                }
                return true;
            }

            std::cout << "Invalid range (try 100 200).\n";
        }
    };

    auto readIntRange = [&](const std::string& prompt, int& minV, int& maxV) {
        long minL = 0;
        long maxL = 0;
        if (!readLongRange(prompt, minL, maxL)) {
            return false;
        }
        minV = static_cast<int>(minL);
        maxV = static_cast<int>(maxL);
        return true;
    };

    bool running = true;
    while (running) { 
        std::cout << "\nMAKE DICISION\n1. Filter predWasAttacked\n2. Filter predAttackedSize\n3. predTrue\n4. End\nChoice: ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cout << "\nEnde\n";
            break;
        }

        int volba;
        {
            std::istringstream iss(line);
            if (!((iss >> volba) && (iss >> std::ws).eof())) {
                std::cout << "Invalid choice.\n";
                continue;
            }
        }

        if (volba == 1) {
            std::string ipS; int mask, pMin, pMax;
            std::cout << "SRC IP: ";
            if (!std::getline(std::cin, ipS)) {
                std::cout << "\nEnde.\n";
                break;
            }
            if (ipS.empty()) {
                std::cout << "Invalid IP.\n";
                continue;
            }

            if (!readIntValue("Mask: ", mask)) {
                std::cout << "\nEnde.\n";
                break;
            }
            if (mask < 0 || mask > 32) {
                std::cout << "Invalid range (1-32).\n";
                continue;
            }

            if (!readIntRange("Ports (min max): ", pMin, pMax)) {
                std::cout << "\nEnde.\n";
                continue;
            }

            DataFrame<FlowRecord> filtered({});
            IP target = createIP(ipS);

            auto predWasAttacked = [&](const FlowRecord& r) {
                return matchWithMask(r.dst_ip, target, mask) && (r.dst_port >= pMin && r.dst_port <= pMax); 
            };
            auto procInsert = procInsertInto(filtered);

            engine.execute(mainDF.begin(), mainDF.end(), predWasAttacked, procInsert);

            std::cout << "\nRes:" << std::endl;
            printFiltered(filtered, engine);

        } else if (volba == 2) {
            long bMin, bMax;
            if (!readLongRange("Bite range (min max): ", bMin, bMax)) {
                std::cout << "\nende.\n";
                continue;
            }

            DataFrame<FlowRecord> filtered({});
            auto predAttackedSize = [&](const FlowRecord& r) { return r.bytes >= bMin && r.bytes <= bMax; };
            auto procInsert = procInsertInto(filtered);
            
            engine.execute(mainDF.begin(), mainDF.end(), predAttackedSize, procInsert);

            std::cout << "\nRes:" << std::endl;
            printFiltered(filtered, engine);

        } else if (volba == 3) {
            std::cout << "\nRes:" << std::endl;
            engine.execute(mainDF.begin(), mainDF.end(), predTrue, procPrint);

        } else if (volba == 4) {
            running = false;
        } else {
            std::cout << "Unknown choice (try 1-4)\n";
        }
    }
    return 0;
}
