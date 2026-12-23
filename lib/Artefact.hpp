#pragma once

#include <filesystem>
#include <utility>

#include "Ids.hpp"

class Artefact {
  public:
    Artefact(std::filesystem::path path, SubmissionId submission_id)
        : path_(std::move(path)), submission_id_(std::move(submission_id)) {}

    SubmissionId getSubmissionId() const { return submission_id_; }
    const std::filesystem::path& getPath() const { return path_; }

  private:
    std::filesystem::path path_;
    SubmissionId submission_id_;
};
