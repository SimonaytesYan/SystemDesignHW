#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include "Assignment.hpp"
#include "BuildReport.hpp"
#include "FileAnalysisService.hpp"
#include "FileStoringService.hpp"
#include "Submission.hpp"

struct SubmissionSummary {
    Submission submission;
    BuildReport report;
};

class OrchestratorI {
  public:
    virtual ~OrchestratorI() = default;

    virtual BuildReport submitWork(Submission&& submission) = 0;
    virtual std::vector<SubmissionSummary> getSummary(const Assignment& assignment) = 0;

    virtual void addAssignment(Assignment&& assignment) = 0;
    virtual std::vector<Assignment> getAssignmentList() = 0;
};

std::unique_ptr<OrchestratorI> getOrchestrator(
    const std::filesystem::path& data_directory = ".fizbuild");
std::unique_ptr<OrchestratorI> getOrchestrator(
    std::unique_ptr<FileStoringServiceI> store,
    std::unique_ptr<FileAnalysisServiceI> analysis);
