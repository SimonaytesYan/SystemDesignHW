#pragma once

#include <chrono>
#include <filesystem>

#include "Assignment.hpp"

class Submission {
  public:
    std::string getStudentLogin() const;
    const Assignment& getAssignment() const;
    std::filesystem::path getOriginFilePath() const;
    std::chrono::system_clock::time_point getDate() const;

    friend class SubmissionBuilder;
  private:
    Submission();

    const Assignment& assignmet_;
    std::string student_login_;
    std::filesystem::path origin_file_path_;
    std::chrono::system_clock::time_point date_;
};

class SubmissionBuilder {
  public:
    SubmissionBuilder& setStudentLogin(std::string student_login);
    SubmissionBuilder& getAssignment(const Assignment& assignment);
    SubmissionBuilder& getOriginFilePath(std::filesystem::path path);
    SubmissionBuilder& getDate(std::chrono::system_clock::time_point date);

    Submission&& buildSubmission() {
        return std::move(submission_);
    }
 private:
    Submission submission_;
};
