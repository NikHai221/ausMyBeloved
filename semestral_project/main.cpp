#include <libds/mm/system_memory_manager.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <functional>
#include "data_frame.hpp"
#include "csv_loader.hpp"
#include <libds/amt/explicit_hierarchy.hpp>
#include <libds/amt/implicit_sequence.hpp>
#include <libds/adt/table.hpp> 

// ==========================================
// OPERATORS FOR IP STRUCTURE
// Enables mathematical comparison in the 
// Treap structure (binary search tree).
// ==========================================

inline bool operator==(const IP& a, const IP& b) {
    return a.ip[0] == b.ip[0] && a.ip[1] == b.ip[1] && 
           a.ip[2] == b.ip[2] && a.ip[3] == b.ip[3];
}

inline bool operator<(const IP& a, const IP& b) {
    for (int i = 0; i < 4; ++i) {
        if (a.ip[i] < b.ip[i]) return true;
        if (a.ip[i] > b.ip[i]) return false;
    }
    return false; // They are strictly equal
}

inline bool operator>(const IP& a, const IP& b) {
    return b < a;
}

inline bool operator!=(const IP& a, const IP& b) {
    return !(a == b);
}

// ==========================================
// OPERATORS FOR FlowRecord STRUCTURE
// Required by libds 'equality_comparable' concept 
// when storing objects into sequences (Level 4)
// ==========================================

inline bool operator==(const FlowRecord& a, const FlowRecord& b) {
    return a.src_ip == b.src_ip && 
           a.dst_ip == b.dst_ip &&
           a.src_port == b.src_port && 
           a.dst_port == b.dst_port &&
           a.packets == b.packets && 
           a.packets_rev == b.packets_rev &&
           a.bytes == b.bytes && 
           a.bytes_rev == b.bytes_rev &&
           a.time_first == b.time_first && 
           a.time_last == b.time_last &&
           a.duration == b.duration;
}

inline bool operator!=(const FlowRecord& a, const FlowRecord& b) {
    return !(a == b);
}

// ==========================================
// OPERATORS FOR IMPLICIT SEQUENCE
// ==========================================

inline bool operator==(const ds::amt::ImplicitSequence<FlowRecord*>& a, const ds::amt::ImplicitSequence<FlowRecord*>& b) {
    if (a.size() != b.size()) return false;
    return &a == &b; 
}

inline bool operator!=(const ds::amt::ImplicitSequence<FlowRecord*>& a, const ds::amt::ImplicitSequence<FlowRecord*>& b) {
    return !(a == b);
}

// ==========================================
// STRUCTURES FOR IP ADDRESS HIERARCHY
// ==========================================

struct IPNodeData {
    int octetValue = -1; 
    ds::amt::ImplicitSequence<FlowRecord*> records; 
    
    bool operator==(const IPNodeData& other) const {
        return octetValue == other.octetValue;
    }
};

using IPHierarchy = ds::amt::MultiWayExplicitHierarchy<IPNodeData>;
using NodeBlock = IPHierarchy::BlockType;

inline IPHierarchy buildIPHierarchy(std::vector<FlowRecord>& rawData) {
    IPHierarchy tree;
    NodeBlock& root = tree.emplaceRoot();
    root.data.octetValue = -1; 
    
    for (FlowRecord& record : rawData) {
        NodeBlock* current = &root;
        for (int i = 0; i < 4; ++i) {
            int searchOctet = record.src_ip.ip[i];
            NodeBlock* nextNode = nullptr;
            size_t sonCount = tree.degree(*current);
            
            for (size_t j = 0; j < sonCount; ++j) {
                NodeBlock* son = tree.accessSon(*current, j);
                if (son != nullptr && son->data.octetValue == searchOctet) {
                    nextNode = son;
                    break;
                }
            }
            
            if (nextNode == nullptr) {
                nextNode = &tree.emplaceSon(*current, sonCount);
                nextNode->data.octetValue = searchOctet;
            }
            current = nextNode;
        }
        current->data.records.emplaceLast().data = &record;
    }
    return tree;
}

class HierarchyNavigator {
private:
    IPHierarchy* m_tree;
    NodeBlock* m_current;

public:
    HierarchyNavigator(IPHierarchy& tree) : m_tree(&tree), m_current(tree.accessRoot()) {}

    NodeBlock* current() const { return m_current; }

    bool canGoUp() const {
        return m_current != nullptr && m_tree->accessParent(*m_current) != nullptr;
    }

    bool goUp() {
        if (canGoUp()) {
            m_current = m_tree->accessParent(*m_current);
            return true;
        }
        return false;
    }

    size_t sonCount() const {
        if (m_current == nullptr) return 0;
        return m_tree->degree(*m_current);
    }

    size_t level() const {
        if (m_current == nullptr) return 0;
        return m_tree->level(*m_current);
    }

    bool goToOctet(int searchOctet) {
        if (m_current == nullptr) return false;
        size_t count = sonCount();
        for (size_t i = 0; i < count; ++i) {
            NodeBlock* son = m_tree->accessSon(*m_current, i);
            if (son != nullptr && son->data.octetValue == searchOctet) {
                m_current = son;
                return true;
            }
        }
        return false; 
    }
};

// ==========================================
// PREDICATES AND HELPER FUNCTIONS FOR FILTERS
// ==========================================

bool predicateAlwaysTrue(const FlowRecord&) {
    return true;
}

void printRecord(FlowRecord& r) {
    r.print();
}

template <typename Collection>
auto insertIntoCollection(Collection& output) {
    return [&](FlowRecord& r) { output.push_back(r); };
}

void printFiltered(DataFrame<FlowRecord>& filtered, UniProc& processor) {
    processor.execute(filtered.begin(), filtered.end(), predicateAlwaysTrue, printRecord);
}

bool matchSubnetMask(const IP& address, const IP& target, int mask) {
    if (mask <= 0) return true;
    if (mask > 32) mask = 32;
    int fullOctets = mask / 8;
    int remainingBits = mask % 8;

    for (int i = 0; i < fullOctets; ++i) {
        if (address.ip[i] != target.ip[i]) return false;
    }
    if (remainingBits > 0 && fullOctets < 4) {
        unsigned char bitMask = 0xFF << (8 - remainingBits);
        return (address.ip[fullOctets] & bitMask) == (target.ip[fullOctets] & bitMask);
    }
    return true;
}

void collectRecords(IPHierarchy& tree, NodeBlock* node, DataFrame<FlowRecord>& output) {
    if (!node) return;
    
    if (tree.level(*node) == 4) {
        for (FlowRecord* ptr : node->data.records) {
            if (ptr != nullptr) {
                output.push_back(*ptr);
            }
        }
        return;
    }
    
    size_t sonCount = tree.degree(*node);
    for (size_t i = 0; i < sonCount; ++i) {
        NodeBlock* son = tree.accessSon(*node, i);
        if (son) collectRecords(tree, son, output);
    }
}

// ==========================================
// CONSOLE INPUT FUNCTIONS
// ==========================================

bool readInteger(const std::string& prompt, int& value) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) return false;
        std::istringstream stream(line);
        if ((stream >> value) && (stream >> std::ws).eof()) return true;
        std::cout << "Invalid value! \n";
    }
}

bool readLongRange(const std::string& prompt, long& minValue, long& maxValue) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) return false;
        for (char& c : line) { if (c == ',' || c == ';' || c == '-') c = ' '; }
        std::istringstream stream(line);
        if ((stream >> minValue >> maxValue) && (stream >> std::ws).eof()) {
            if (minValue > maxValue) std::swap(minValue, maxValue);
            return true;
        }
        std::cout << "Invalid range (try e.g. 100 200).\n";
    }
}

bool readIntRange(const std::string& prompt, int& minValue, int& maxValue) {
    long minL = 0, maxL = 0;
    if (!readLongRange(prompt, minL, maxL)) return false;
    minValue = static_cast<int>(minL);
    maxValue = static_cast<int>(maxL);
    return true;
}

// ==========================================
//              MAIN FUNCTION
// ==========================================

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Invalid input - missing file name\n";
        return 1;
    }
    std::vector<FlowRecord> rawData;
    rawData = loadCSV(argv[1]);

    if (rawData.empty()) {
        std::cerr << "Program terminated: invalid file or empty data.\n";
        return 1;
    }

    // Build hierarchy (Tree)
    IPHierarchy ipTree = buildIPHierarchy(rawData);
    HierarchyNavigator navigator(ipTree);
    
    // Build Treap table
    ds::adt::Treap<IP, ds::amt::ImplicitSequence<FlowRecord*>> ipTable;

    for (FlowRecord& r : rawData) {
        if (!ipTable.contains(r.src_ip)) {
            ipTable.insert(r.src_ip, ds::amt::ImplicitSequence<FlowRecord*>());
        }
        ipTable.find(r.src_ip).emplaceLast().data = &r;
    }

    DataFrame<FlowRecord> mainDataFrame(std::move(rawData));
    UniProc uniProcessor;

    bool appRunning = true;
    while (appRunning) { 
        std::cout << "\n=============================================\n";
        std::cout << "--- MAIN MENU ---\n";
        std::cout << "[Hierarchy] Current depth (0 = root, 4 = leaf): " << navigator.level() << "\n";
        
        if (navigator.level() < 4) {
            size_t count = navigator.sonCount();
            if (count > 0) {
                std::cout << "Available branches (octets): ";
                for (size_t i = 0; i < count; ++i) {
                    NodeBlock* son = ipTree.accessSon(*navigator.current(), i);
                    if (son) std::cout << son->data.octetValue << " ";
                }
                std::cout << "\n";
            } else {
                std::cout << "No subordinate octets.\n";
            }
        } else {
            std::cout << "You have reached a leaf (all IP address octets specified).\n";
        }

        std::cout << "\nACTIONS:\n";
        std::cout << " 1. Go deeper into a sub-branch (select octet)\n";
        std::cout << " 2. Go one level up (step back)\n";
        std::cout << " 3. Filter / Print records in the current subtree\n";
        std::cout << " 4. Quick search via table (enter exact source IP)\n";
        std::cout << " 5. Exit program\n";
        std::cout << "Your choice: ";
        
        std::string menuInput;
        if (!std::getline(std::cin, menuInput)) break;

        int choice;
        std::istringstream stream(menuInput);
        if (!(stream >> choice)) {
            std::cout << "Invalid input. Enter a number (1-5).\n";
            continue;
        }

        // --- Navigation ---
        if (choice == 1) {
            if (navigator.level() >= 4) {
                std::cout << "-> You are at a leaf node, cannot go deeper.\n";
            } else {
                int targetOctet;
                if (readInteger("Enter the octet value you want to navigate to: ", targetOctet)) {
                    if (navigator.goToOctet(targetOctet)) {
                        std::cout << "-> Successfully navigated to octet " << targetOctet << ".\n";
                    } else {
                        std::cout << "-> Error: Octet " << targetOctet << " is not present in this branch!\n";
                    }
                }
            }
        } 
        else if (choice == 2) {
            if (navigator.goUp()) {
                std::cout << "-> Moved one level up.\n";
            } else {
                std::cout << "-> You are at the root, cannot go any higher.\n";
            }
        } 
        
        // --- Filter execution / Printing ---
        else if (choice == 3) {
            DataFrame<FlowRecord>* dataToFilter;
            DataFrame<FlowRecord> collectedData({}); 

            if (navigator.level() == 0) {
                dataToFilter = &mainDataFrame;
                std::cout << "\n-> Preparing data from the entire file (" << dataToFilter->size() << " records).\n";
            } else {
                collectRecords(ipTree, navigator.current(), collectedData);
                dataToFilter = &collectedData;
                std::cout << "\n-> Preparing data from the current subtree (" << dataToFilter->size() << " records).\n";
            }

            if (dataToFilter->size() == 0) {
                std::cout << "No data to process.\n";
                continue;
            }

            std::cout << "\nSelect filter type:\n";
            std::cout << " 1. Filter by Destination IP and Ports\n";
            std::cout << " 2. Filter by transferred bytes\n";
            std::cout << " 3. No filter (select all records)\n";
            
            int filterType;
            if (!readInteger("Your choice (1-3): ", filterType)) continue;

            std::function<bool(const FlowRecord&)> selectedPredicate;

            if (filterType == 1) {
                std::string ipText; int mask, portMin, portMax;
                std::cout << "Destination IP (DST IP): ";
                if (!std::getline(std::cin, ipText) || ipText.empty()) continue;
                if (!readInteger("Subnet mask (0-32): ", mask)) continue;
                if (!readIntRange("Ports (min max): ", portMin, portMax)) continue;

                IP targetIP = createIP(ipText);
                selectedPredicate = [targetIP, mask, portMin, portMax](const FlowRecord& r) { 
                    return matchSubnetMask(r.dst_ip, targetIP, mask) && (r.dst_port >= portMin && r.dst_port <= portMax); 
                };
            } 
            else if (filterType == 2) {
                long bytesMin, bytesMax;
                if (!readLongRange("Bytes range (min max): ", bytesMin, bytesMax)) continue;

                selectedPredicate = [bytesMin, bytesMax](const FlowRecord& r) { 
                    return r.bytes >= bytesMin && r.bytes <= bytesMax; 
                };
            } 
            else if (filterType == 3) {
                selectedPredicate = predicateAlwaysTrue;
            } else {
                std::cout << "Unknown filter choice.\n";
                continue;
            }

            // === SORTING LOGIC INTERSECTION (Level 4) ===
            std::cout << "Do you want to SORT the retrieved data before printing (Level 4)? (y/n): ";
            std::string sortAnswer;
            std::getline(std::cin, sortAnswer);

            if (sortAnswer == "y" || sortAnswer == "Y") {
                std::cout << "\nSelect sorting comparator:\n";
                std::cout << " 1. compareDurations (by flow duration, ascending)\n";
                std::cout << " 2. comparePackets (by sent packets, ascending)\n";
                int comparatorChoice;
                if (!readInteger("Your choice (1-2): ", comparatorChoice)) continue;

                std::function<bool(const FlowRecord&, const FlowRecord&)> comparator;
                std::function<void(const FlowRecord&)> printProc;

                if (comparatorChoice == 1) {
                    comparator = [](const FlowRecord& a, const FlowRecord& b) {
                        return a.duration < b.duration;
                    };
                    printProc = [](const FlowRecord& r) {
                        r.print();
                        std::cout << "  -> [Sorted by: duration = " << r.duration << "]\n";
                    };
                } else if (comparatorChoice == 2) {
                    comparator = [](const FlowRecord& a, const FlowRecord& b) {
                        if (a.packets == b.packets) {
                            return a.packets_rev < b.packets_rev;
                        }
                        return a.packets < b.packets;
                    };
                    printProc = [](const FlowRecord& r) {
                        r.print();
                        std::cout << "  -> [Sorted by: packets = " << r.packets << ", packets_rev = " << r.packets_rev << "]\n";
                    };
                } else {
                    std::cout << "Unknown comparator choice.\n";
                    continue;
                }

                ds::amt::ImplicitSequence<FlowRecord> sortedStructure;
                auto procInsertInto = [&sortedStructure](const FlowRecord& r) {
                    sortedStructure.emplaceLast().data = r;
                };

                // Filter data into the sequence structure
                uniProcessor.execute(dataToFilter->begin(), dataToFilter->end(), selectedPredicate, procInsertInto);

                if (sortedStructure.size() == 0) {
                    std::cout << "Filter returned no data to sort.\n";
                    continue;
                }

                std::cout << "Starting QuickSort... (" << sortedStructure.size() << " records)\n";
                Sorter<FlowRecord> sorter;
                sorter.sort(sortedStructure, comparator);

                std::cout << "\n--- FILTER RESULT (SORTED DATA) ---\n";
                uniProcessor.execute(sortedStructure.begin(), sortedStructure.end(), predicateAlwaysTrue, printProc);

            } else {
                // Original unsorted behavior
                DataFrame<FlowRecord> filteredData({});
                uniProcessor.execute(dataToFilter->begin(), dataToFilter->end(), selectedPredicate, insertIntoCollection(filteredData));
                
                std::cout << "\n--- FILTER RESULT (UNSORTED DATA) ---\n";
                if (filteredData.size() == 0) {
                    std::cout << "Filter returned no data.\n";
                } else {
                    printFiltered(filteredData, uniProcessor);
                }
            }
        } 
        
        // --- Table ---
        else if (choice == 4) {
            std::cout << "\n--- TABLE SEARCH (SRC IP) ---\n";
            std::cout << "Enter source IP address (e.g., 147.32.84.165): ";
            std::string searchIpText;
            
            if (std::getline(std::cin, searchIpText) && !searchIpText.empty()) {
                IP searchIp = createIP(searchIpText);

                if (ipTable.contains(searchIp)) {
                    auto& foundRecords = ipTable.find(searchIp);
                    
                    std::cout << "\n-> Found " << foundRecords.size() << " records for IP " << searchIpText << ":\n";
                    for (FlowRecord* ptr : foundRecords) {
                        if (ptr != nullptr) {
                            ptr->print();
                        }
                    }
                } else {
                    std::cout << "\n-> Info: No records exist for IP address " << searchIpText << ".\n";
                }
            }
        } 
        
        // --- Exit ---
        else if (choice == 5) {
            appRunning = false;
            std::cout << "Exiting program.\n";
        } 
        else {
            std::cout << "Unknown menu choice. Try again.\n";
        }
    }
    
    return 0;
}
