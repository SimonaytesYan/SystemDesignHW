#pragma once

#include "Submission.hpp"

class BuildReport {
  public:
    enum class Status {
        OK,
        BUILD_FAILED,
        TESTS_FAILED
    };

    BuildReport(const Submission& submission);

    void ok();
    void buildFailed();
    void testsFailed();

    std::string statusToStr(Status);

  private:
    Status status_;
    const Submission& submission_;
};