#ifndef COMPLEXITIES_TABLE_ANALYZER_HPP
#define COMPLEXITIES_TABLE_ANALYZER_HPP

#include "complexity_analyzer.hpp"
#include <libds/adt/table.hpp>
#include <iostream>
// TODO: Tu si zmeň typ tabuľky podľa toho, akú si použil v semestrálnej práci.
using AnalyzedTableType = ds::adt::Treap<int, int>;

namespace cmx {

    class TableAnalyzer : public ComplexityAnalyzer<AnalyzedTableType> {
    protected:
        explicit TableAnalyzer(const std::string& name) : ComplexityAnalyzer<AnalyzedTableType>(name) {}

        void growToSize(AnalyzedTableType &structure, std::size_t size) override {
            std::size_t currentSize = structure.size();
            for (std::size_t i = currentSize; i < size; ++i) {
                structure.insert(i, i); 
            }
        }
    };

    class TableInsertAnalyzer : public TableAnalyzer {
    public:
        explicit TableInsertAnalyzer(const std::string &name) : TableAnalyzer(name) {}

    protected:
        void executeOperation(AnalyzedTableType &structure) override {
            structure.insert(structure.size(), 42);
            
        }
    };

    class TableFindAnalyzer : public TableAnalyzer {
    public:
        explicit TableFindAnalyzer(const std::string &name) : TableAnalyzer(name) {}

    protected:
        void executeOperation(AnalyzedTableType &structure) override {
            int* data = nullptr;
            
            structure.tryFind(structure.size() / 2, data);
          
            
        }
    };

} // namespace cmx

#endif