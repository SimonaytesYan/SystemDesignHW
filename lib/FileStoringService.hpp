#pragma once

#include "Artefact.hpp"
#include "Assignment.hpp"
#include "Submission.hpp"

class FileStoringServiceI {
  public:
    Artefact storeSubmission(const Submission& submission);
    void storeAssignment(const Assignment& Assignment);

    std::vector<Submission> getSubmissionList();
    std::vector<Submission> getAssignmentList();
};

std::unique_ptr<FileStoringServiceI> getFileStoringService();
