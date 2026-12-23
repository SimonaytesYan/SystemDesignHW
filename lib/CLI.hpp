#pragma once

#include <iostream>

class ComandLineInterface {
  public:
    enum UserType {
        Teacher,
        Student
    };

    ComandLineInterface(OrchestratorI& orchestrator_);
    void run() {
        std::cout << "\n=========Welcome into MIPTBuild=========\n";
        std::cout << "Select teacher[" << Teacher << "] or student[" << Student << "]\n";

        int user_type;
        std::cin >> user_type;

        switch (UserType(user_type))
        {
        case Teacher:
            checkSubmissions();
        case Student:
            submitNewWork();
        default:
            std::cout << "Unknown user type\n";
            return;
        }
    }

  private:
    void submitNewWork() {
        SubmissionBuilder builder;
        // TODO: build submission
        Submission submission = builder.buildSubmission();

        auto build_report = orchestrator_.submitWork(std::move(submission));

        // TODO: print build report
    }

    void addAssignment() {

    }

    void checkSubmissions() {
    }

  private:
    OrchestratorI& orchestrator_;
};