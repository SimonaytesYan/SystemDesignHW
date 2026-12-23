#pragma once

#include <string>

#include "Ids.hpp"

class Assignment {
  public:
    explicit Assignment(std::string name, AssignmentId id = {});

    AssignmentId getId() const;
    const std::string& getName() const;

  private:
    AssignmentId id_;
    std::string name_;
};
