#pragma once

#include "BuildReport.hpp"
#include "FileAnalysisService.hpp"
#include "FileStoringService.hpp"
#include "Submission.hpp"

class OrchestratorI {
  public:
    void submitWork(Submission&& submission);
    void addAssignment(Assignment&& assignment);

    const std::vector<BuildReport>& getAssignmentSummary(const Assignment& assignment);
    const std::vector<Assignment>& getAssignmentList();
};

std::unique_ptr<OrchestratorI> getOrchestrator();
