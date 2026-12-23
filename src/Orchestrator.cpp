#include <vector>

#include "Orchestrator.hpp"


class Orchestartor : OrchestratorI {
  private:
    std::vector<Artefact> artefacts_;
    std::vector<Assignment> assignments_;
    std::unique_ptr<FileAnalysisServiceI> file_analysis_service_;
    std::unique_ptr<FileStoringServiceI> file_analysis_service_;
};

std::unique_ptr<OrchestratorI> getOrchestrator() {
    // TODO: restore assignment and submission from local files
}