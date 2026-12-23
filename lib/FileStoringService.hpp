#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include "Artefact.hpp"
#include "Assignment.hpp"
#include "Submission.hpp"

class FileStoringServiceI {
  public:
    virtual ~FileStoringServiceI() = default;

    virtual Artefact storeSubmission(const Submission& submission) = 0;
    virtual void storeAssignment(const Assignment& assignment) = 0;

    virtual std::vector<Submission> getSubmissionList() = 0;
    virtual std::vector<Assignment> getAssignmentList() = 0;
};

std::unique_ptr<FileStoringServiceI> getFileStoringService(
    const std::filesystem::path& root = ".fizbuild/store",
    const std::filesystem::path& data_directory = {});
