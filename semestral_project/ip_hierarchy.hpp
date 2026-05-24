#ifndef IP_HIERARCHY_HPP
#define IP_HIERARCHY_HPP

#include <libds/amt/explicit_hierarchy.hpp>
#include <libds/amt/sequence.hpp>
#include <vector>
#include "csv_loader.hpp" // Potrebné kvôli štruktúre FlowRecord

// Štruktúra reprezentujúca dáta v jednom uzle hierarchie
struct IPNodeData {
    int octetValue = -1; 
    
    // Zoznam smerníkov na reálne záznamy
    ds::amt::ImplicitSequence<FlowRecord*> records;

    bool operator==(const IPNodeData& other) const {
        return octetValue == other.octetValue;
    }
};

using IPHierarchy = ds::amt::MultiWayExplicitHierarchy<IPNodeData>;
using NodeBlock = IPHierarchy::BlockType;

// Funkcia na vybudovanie stromu
    inline IPHierarchy buildIPHierarchy(std::vector<FlowRecord>& rawData) {
    IPHierarchy tree;
    
    NodeBlock& root = tree.emplaceRoot();
    root.data.octetValue = -1; 
    
    for (FlowRecord& record : rawData) {
        NodeBlock* current = &root;
        
        for (int i = 0; i < 4; ++i) {
            int targetOctet = record.src_ip.ip[i];
            NodeBlock* nextNode = nullptr;
            size_t degree = tree.degree(*current);
            
            for (size_t j = 0; j < degree; ++j) {
                NodeBlock* son = tree.accessSon(*current, j);
                if (son != nullptr && son->data.octetValue == targetOctet) {
                    nextNode = son;
                    break;
                }
            }
            
            if (nextNode == nullptr) {
                nextNode = &tree.emplaceSon(*current, degree);
                nextNode->data.octetValue = targetOctet;
            }
            
            current = nextNode;
        }
        
        current->data.records.emplaceLast().data = &record;
    }
    
    return tree;
}

class IPHierarchyNavigator {
private:
    IPHierarchy* m_tree;
    NodeBlock* m_current;

public:
    IPHierarchyNavigator(IPHierarchy& tree) : m_tree(&tree), m_current(tree.accessRoot()) {}

    NodeBlock* current() const {
        return m_current;
    }

    bool canMoveUp() const {
        return m_current != nullptr && m_tree->accessParent(*m_current) != nullptr;
    }

    bool moveUp() {
        if (canMoveUp()) {
            m_current = m_tree->accessParent(*m_current);
            return true;
        }
        return false;
    }

    size_t degree() const {
        if (m_current == nullptr) return 0;
        return m_tree->degree(*m_current);
    }

    size_t level() const {
        if (m_current == nullptr) return 0;
        return m_tree->level(*m_current);
    }

    // NOVÁ METÓDA: Presun na syna podľa konkrétnej hodnoty oktetu
    bool moveToOctet(int targetOctet) {
        if (m_current == nullptr) return false;

        size_t currentDegree = degree();
        // Prejdeme všetkých synov aktuálneho uzla
        for (size_t i = 0; i < currentDegree; ++i) {
            NodeBlock* son = m_tree->accessSon(*m_current, i);
            // Ak má syn hľadanú hodnotu oktetu, presunieme sa na neho
            if (son != nullptr && son->data.octetValue == targetOctet) {
                m_current = son;
                return true; // Presun bol úspešný
            }
        }
        
        return false; // Syn s danou hodnotou sa nenašiel
    }
};





#endif // IP_HIERARCHY_HPP