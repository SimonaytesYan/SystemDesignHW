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

    BuildReport(SubmissionId submission_id, Status status, std::string details = {});

    SubmissionId getSubmissionId() const { return submission_id_; }
    Status getStatus() const;
    const std::string& getDetails() const;
    bool isSuccessful() const;

    void ok();
    void buildFailed();
    void testsFailed();

    static std::string statusToStr(Status status);

  private:
    Status status_;
    SubmissionId submission_id_;
    std::string details_;
};
