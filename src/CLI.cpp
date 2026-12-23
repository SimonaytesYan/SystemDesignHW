#include "CLI.hpp"

#include <charconv>
#include <chrono>
#include <cstddef>
#include <exception>
#include <iostream>
#include <string>
#include <system_error>
#include <utility>

namespace {

std::optional<std::string> prompt(const std::string& message) {
    std::cout << message;
    std::string answer;
    if (!std::getline(std::cin, answer)) {
        return std::nullopt;
    }
    return answer;
}

void printReport(const BuildReport& report) {
    std::cout << BuildReport::statusToStr(report.getStatus())
              << " | Успех: " << (report.isSuccessful() ? "да" : "нет")
              << " | " << report.getDetails() << '\n';
}

}  // namespace

ComandLineInterface::ComandLineInterface(OrchestratorI& orchestrator)
    : orchestrator_(orchestrator) {}

void ComandLineInterface::run() {
    std::cout << "ФизBuild\n";
    while (const auto role = prompt("\n0. Преподаватель\n1. Студент\n2. Выход\n> ")) {
        try {
            if (*role == std::to_string(Teacher)) {
                const auto action = prompt("1. Добавить задание\n2. Сводка по заданию\n> ");
                if (!action) {
                    return;
                }
                if (*action == "1") {
                    addAssignment();
                } else if (*action == "2") {
                    checkSubmissions();
                } else {
                    std::cout << "Неизвестный пункт меню.\n";
                }
            } else if (*role == std::to_string(Student)) {
                submitNewWork();
            } else if (*role == "2") {
                return;
            } else {
                std::cout << "Неизвестный пункт меню.\n";
            }
        } catch (const std::exception& error) {
            std::cerr << "Ошибка: " << error.what() << '\n';
        }
        if (!std::cin) {
            return;
        }
    }
}

void ComandLineInterface::submitNewWork() {
    const auto assignment = selectAssignment();
    if (!assignment) {
        return;
    }
    const auto login = prompt("Логин студента > ");
    if (!login) {
        return;
    }
    const auto path = prompt("Путь к файлу или папке > ");
    if (!path) {
        return;
    }

    auto submission = SubmissionBuilder()
        .setAssignmentId(assignment->getId())
        .setStudentLogin(*login)
        .getOriginFilePath(*path)
        .getDate(std::chrono::system_clock::now())
        .buildSubmission();
    const auto report = orchestrator_.submitWork(std::move(submission));
    std::cout << "Сдача " << report.getSubmissionId().value << " | ";
    printReport(report);
}

void ComandLineInterface::addAssignment() {
    if (const auto name = prompt("Название задания > ")) {
        orchestrator_.addAssignment(Assignment(*name));
        std::cout << "Задание добавлено.\n";
    }
}

void ComandLineInterface::checkSubmissions() {
    const auto assignment = selectAssignment();
    if (!assignment) {
        return;
    }
    const auto summary = orchestrator_.getSummary(*assignment);
    if (summary.empty()) {
        std::cout << "По этому заданию пока нет сдач.\n";
        return;
    }

    std::cout << "Сводка по заданию «" << assignment->getName() << "»\n";
    for (const auto& entry : summary) {
        std::cout << entry.submission.getStudentLogin() << " | "
                  << entry.submission.getSubmissionId().value << " | ";
        printReport(entry.report);
    }
}

std::optional<Assignment> ComandLineInterface::selectAssignment() {
    const auto assignments = orchestrator_.getAssignmentList();
    if (assignments.empty()) {
        std::cout << "Преподаватель ещё не добавил задания.\n";
        return std::nullopt;
    }
    for (std::size_t index = 0; index < assignments.size(); ++index) {
        std::cout << index + 1 << ". " << assignments[index].getName() << '\n';
    }

    const auto answer = prompt("Номер задания > ");
    if (!answer) {
        return std::nullopt;
    }
    std::size_t number = 0;
    const char* end = answer->data() + answer->size();
    const auto result = std::from_chars(answer->data(), end, number);
    if (result.ec != std::errc{} || result.ptr != end || number == 0 || number > assignments.size()) {
        std::cout << "Номер задания вне списка.\n";
        return std::nullopt;
    }
    return assignments[number - 1];
}
