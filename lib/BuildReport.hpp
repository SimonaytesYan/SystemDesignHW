#pragma once

#include <string>
#include <utility>

#include "Ids.hpp"

class BuildReport {
  public:
    enum class Status {
        OK,
        BUILD_FAILED,
        ANALYSE_UNACCESSABLE
    };

    BuildReport(SubmissionId submission_id, Status status)
        : status_(status), submission_id_(std::move(submission_id)) {}

    SubmissionId getSubmissionId() const { return submission_id_; }

    void ok();
    void buildFailed();
    void testsFailed();

    std::string statusToStr(Status);

  private:
    Status status_;
    SubmissionId submission_id_;
};
