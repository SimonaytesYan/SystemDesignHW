#pragma once

#include <filesystem>
#include <memory>
#include <optional>

#include "Artefact.hpp"
#include "BuildReport.hpp"

class FileAnalysisServiceI {
  public:
    virtual ~FileAnalysisServiceI() = default;

    virtual BuildReport analyseArtefact(const Artefact& artefact) = 0;
    virtual std::optional<BuildReport> getReport(const SubmissionId& submission_id) = 0;
};

std::unique_ptr<FileAnalysisServiceI> getFileAnalysisService(
    const std::filesystem::path& root = ".fizbuild/reports");
