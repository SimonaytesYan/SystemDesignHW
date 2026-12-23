#include "BuildReport.hpp"

BuildReport::BuildReport(SubmissionId submission_id, Status status, std::string details)
    : status_(status), submission_id_(std::move(submission_id)), details_(std::move(details)) {}

BuildReport::Status BuildReport::getStatus() const {
    return status_;
}

const std::string& BuildReport::getDetails() const {
    return details_;
}

bool BuildReport::isSuccessful() const {
    return status_ == Status::OK;
}

void BuildReport::ok() {
    status_ = Status::OK;
    details_.clear();
}

void BuildReport::buildFailed() {
    status_ = Status::BUILD_FAILED;
    details_.clear();
}

void BuildReport::testsFailed() {
    buildFailed();
}

std::string BuildReport::statusToStr(Status status) {
    switch (status) {
        case Status::OK:
            return "OK";
        case Status::BUILD_FAILED:
            return "BUILD_FAILED";
        case Status::ANALYSE_UNACCESSABLE:
            return "ANALYSIS_UNAVAILABLE";
    }
    return "UNKNOWN";
}
