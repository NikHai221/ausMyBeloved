#include "list_analyzer.hpp"


int main() {

    // TODO 01
    
    cmx::VectorInsertAnalyzer via("VectorAnalizer");
    via.setReplicationCount(100);
    via.setStepCount(10);
    via.setStepSize(1000);
    via.setOutputDirectory(".");
    via.analyze();


}
