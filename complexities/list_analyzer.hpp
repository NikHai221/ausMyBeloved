#ifndef COMPLEXITIES_LIST_ANALYZER_HPP
#define COMPLEXITIES_LIST_ANALYZER_HPP

#include "complexity_analyzer.hpp"

#include <random>
#include <vector>

namespace cmx {


// TODO 01
class VectorAnalyzer : public ComplexityAnalyzer<std::vector<int>> {
//private:
    // std::default_random_engine m_rngData;
    // std::default_random_engine m_rngIndex;
    // std::size_t index;
    // int m_data;
protected:
    VectorAnalyzer(const std::string& name);
    void growToSize(std::vector<int> &structure, std::size_t size) override;
    //std::size_t getRandomIndex() const;
    //int getRandomData() const;
protected: 
    size_t m_indexMiddle;
};

class VectorInsertAnalyzer : public VectorAnalyzer {
public:
    VectorInsertAnalyzer(const std::string &name);
protected:
    void executeOperation(std::vector<int> &structure) override;
};

class VectorInsertIntoMiddleAnalyzer : public VectorAnalyzer {
public:
    VectorInsertIntoMiddleAnalyzer(const std::string &name);
protected:
    void executeOperation(std::vector<int> &structure) override;
};





} // namespace cmx

#endif
