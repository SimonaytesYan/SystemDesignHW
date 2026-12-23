#include "FileStoringService.hpp"

#include "LocalRecords.hpp"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace fs = std::filesystem;

namespace {

class FileStoringService final : public FileStoringServiceI {
  public:
    explicit FileStoringService(const fs::path& root)
        : assignments_(root / "assignments"), submissions_(root / "submissions") {}

    Artefact storeSubmission(const Submission& submission) override {
        const auto assignment_id = submission.getAssignmentId();
        const auto assignment = local_records::pathForId(assignments_, assignment_id.value);
        const auto login = submission.getStudentLogin();
        const auto source = submission.getOriginFilePath();

        if (!fs::is_regular_file(assignment / "metadata")) {
            throw std::invalid_argument("Задание не найдено: " + assignment_id.value);
        }
        if (login.empty()) {
            throw std::invalid_argument("Укажите логин студента");
        }
        if (!fs::is_regular_file(source)) {
            throw std::invalid_argument("Файл сдачи не найден или не является обычным файлом: " + source.string());
        }

        local_records::PendingDirectory directory(submissions_);
        const auto stored_file = directory.path() / "artifact";
        fs::copy_file(source, stored_file);

        const auto timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
            submission.getDate().time_since_epoch());
        std::ostringstream metadata;
        metadata << std::quoted(assignment_id.value) << '\n'
                 << std::quoted(login) << '\n'
                 << std::quoted(source.string()) << '\n'
                 << timestamp.count() << '\n';

        Artefact artefact(stored_file, SubmissionId{directory.path().filename().string()});
        local_records::writeAtomically(directory.path() / "metadata", metadata.str());
        directory.keep();
        return artefact;
    }

    void storeAssignment(const Assignment& assignment) override {
        if (assignment.getName().empty()) {
            throw std::invalid_argument("Укажите название задания");
        }

        std::ostringstream metadata;
        metadata << std::quoted(assignment.getName()) << '\n';

        local_records::PendingDirectory directory(assignments_);
        local_records::writeAtomically(directory.path() / "metadata", metadata.str());
        directory.keep();
    }

    std::vector<Submission> getSubmissionList() override {
        std::vector<Submission> submissions;
        for (const auto& metadata : local_records::metadataFiles(submissions_)) {
            std::ifstream input(metadata);
            std::string assignment_id;
            std::string login;
            std::string source;
            std::chrono::nanoseconds::rep timestamp;
            if (!(input >> std::quoted(assignment_id) >> std::quoted(login)
                        >> std::quoted(source) >> timestamp)) {
                throw std::runtime_error("Не удалось прочитать данные сдачи: " + metadata.string());
            }

            const auto time_since_epoch = std::chrono::duration_cast<std::chrono::system_clock::duration>(
                std::chrono::nanoseconds(timestamp));
            submissions.push_back(SubmissionBuilder()
                .setAssignmentId(AssignmentId{std::move(assignment_id)})
                .setSubmissionId(SubmissionId{metadata.parent_path().filename().string()})
                .setStudentLogin(std::move(login))
                .getOriginFilePath(std::move(source))
                .getDate(std::chrono::system_clock::time_point(time_since_epoch))
                .buildSubmission());
        }
        return submissions;
    }

    std::vector<Assignment> getAssignmentList() override {
        std::vector<Assignment> assignments;
        for (const auto& metadata : local_records::metadataFiles(assignments_)) {
            std::ifstream input(metadata);
            std::string name;
            if (!(input >> std::quoted(name))) {
                throw std::runtime_error("Не удалось прочитать данные задания: " + metadata.string());
            }
            assignments.emplace_back(std::move(name), AssignmentId{metadata.parent_path().filename().string()});
        }
        return assignments;
    }

  private:
    fs::path assignments_;
    fs::path submissions_;
};

}  // namespace

std::unique_ptr<FileStoringServiceI> getFileStoringService(const fs::path& root) {
    return std::make_unique<FileStoringService>(root);
}
