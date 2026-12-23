#pragma once

#include "BuildReport.hpp"
#include "FileAnalysisService.hpp"
#include "FileStoringService.hpp"
#include "Submission.hpp"

class OrchestratorI {
  public:
    BuildReport submitWork(Submission&& submission);
    const std::vector<BuildReport>& getSummary(const Assignment& assignment);

    void addAssignment(Assignment&& assignment);
    const std::vector<Assignment>& getAssignmentList();
};

std::unique_ptr<OrchestratorI> getOrchestrator();
