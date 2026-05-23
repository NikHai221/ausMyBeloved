#include "list_analyzer.hpp"

namespace cmx {


// TODO 01
    
    VectorAnalyzer::VectorAnalyzer(const std::string& name) :
        ComplexityAnalyzer<std::vector<int>>(name)
    {
            this->registerBeforeOperation(
                [&](std::vector<int>& v){
                    m_indexMiddle = v.size() / 2;
                }
            );
    }

    void VectorAnalyzer::growToSize(std::vector<int> &structure, std::size_t size) {
        while (structure.size() < size) {
            structure.push_back(0);
        }
    }
    /*std::size_t VectorAnalyzer::getRandomIndex() const {

    }
    int VectorAnalyzer::getRandomData() const {

    }*/

    VectorInsertAnalyzer::VectorInsertAnalyzer(const std::string& name): 
    VectorAnalyzer(name)
    {}

    void VectorInsertAnalyzer::executeOperation(std::vector<int> &structure) {
        structure.push_back(1);
    }

    VectorInsertIntoMiddleAnalyzer::VectorInsertIntoMiddleAnalyzer(const std::string& name): 
    VectorAnalyzer(name)
    {}

    void VectorInsertIntoMiddleAnalyzer::executeOperation(std::vector<int> &structure) {
        structure.insert(structure.begin() + this->m_indexMiddle, 1);
    }

} // namespace cmx
