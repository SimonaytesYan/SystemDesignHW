#include "Submission.hpp"

std::string Submission::getStudentLogin() const {
    return student_login_;
}

std::filesystem::path Submission::getOriginFilePath() const {
    return origin_file_path_;
}

std::chrono::system_clock::time_point Submission::getDate() const {
    return date_;
}

SubmissionBuilder& SubmissionBuilder::setStudentLogin(std::string student_login) {
    submission_.student_login_ = std::move(student_login);
    return *this;
}

SubmissionBuilder& SubmissionBuilder::setAssignmentId(AssignmentId assignment_id) {
    submission_.assignment_id_ = std::move(assignment_id);
    return *this;
}

SubmissionBuilder& SubmissionBuilder::setSubmissionId(SubmissionId submission_id) {
    submission_.submission_id_ = std::move(submission_id);
    return *this;
}

SubmissionBuilder& SubmissionBuilder::getOriginFilePath(std::filesystem::path path) {
    submission_.origin_file_path_ = std::move(path);
    return *this;
}

SubmissionBuilder& SubmissionBuilder::getDate(std::chrono::system_clock::time_point date) {
    submission_.date_ = date;
    return *this;
}
