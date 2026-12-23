#pragma once

#include <filesystem>

#include "Submission.hpp"

class Artefact {
  private:
    std::filesystem::path path_;
    const Submission& submission_;
};