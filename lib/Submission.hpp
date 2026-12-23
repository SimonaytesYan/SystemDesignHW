#pragma once

#include <chrono>
#include <filesystem>
#include <string>
#include <utility>

#include "Ids.hpp"

class Submission {
  public:
    std::string getStudentLogin() const;
    AssignmentId getAssignmentId() const { return assignment_id_; }
    SubmissionId getSubmissionId() const { return submission_id_; }
    std::filesystem::path getOriginFilePath() const;
    std::chrono::system_clock::time_point getDate() const;

    friend class SubmissionBuilder;
  private:
    Submission() = default;

    AssignmentId assignment_id_;
    SubmissionId submission_id_;
    std::string student_login_;
    std::filesystem::path origin_file_path_;
    std::chrono::system_clock::time_point date_;
};

class SubmissionBuilder {
  public:
    SubmissionBuilder& setStudentLogin(std::string student_login);
    SubmissionBuilder& setAssignmentId(AssignmentId assignment_id);
    SubmissionBuilder& setSubmissionId(SubmissionId submission_id);
    SubmissionBuilder& getOriginFilePath(std::filesystem::path path);
    SubmissionBuilder& getDate(std::chrono::system_clock::time_point date);

    Submission buildSubmission() {
        return std::move(submission_);
    }
 private:
    Submission submission_;
};
