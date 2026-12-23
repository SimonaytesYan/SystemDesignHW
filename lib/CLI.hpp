#pragma once

#include <optional>

#include "Orchestrator.hpp"

class ComandLineInterface {
  public:
    enum UserType {
        Teacher,
        Student
    };

    explicit ComandLineInterface(OrchestratorI& orchestrator);
    void run();

  private:
    void submitNewWork();
    void addAssignment();
    void checkSubmissions();
    std::optional<Assignment> selectAssignment();

    OrchestratorI& orchestrator_;
};
