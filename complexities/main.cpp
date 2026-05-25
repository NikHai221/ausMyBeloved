#include "list_analyzer.hpp"
#include "table_analyzer.hpp"

int main() {

    // TODO 01
    
    cmx::TableInsertAnalyzer insertAnalyzer("TableInsert");
    insertAnalyzer.setReplicationCount(50); 
    insertAnalyzer.setStepCount(100);         
    insertAnalyzer.setStepSize(10000);      
    insertAnalyzer.setOutputDirectory(".");
    insertAnalyzer.analyze();

    cmx::TableFindAnalyzer findAnalyzer("TableFind");
    findAnalyzer.setReplicationCount(50);
    findAnalyzer.setStepCount(100);
    findAnalyzer.setStepSize(10000);
    findAnalyzer.setOutputDirectory(".");
    findAnalyzer.analyze();

    return 0;

}
