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
    FileStoringService(const fs::path& root, const fs::path& data_directory)
        : assignments_(root / "assignments"), submissions_(root / "submissions"),
          data_directory_(data_directory.empty() ? root : data_directory) {}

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
        const auto source_status = fs::status(source);
        if (!fs::is_regular_file(source_status) && !fs::is_directory(source_status)) {
            throw std::invalid_argument("Укажите путь к существующему файлу или папке: " + source.string());
        }

        local_records::PendingDirectory directory(submissions_);
        const auto stored_path = directory.path() / "artifact";
        if (fs::is_directory(source_status)) {
            copyDirectory(source, stored_path);
        } else {
            fs::copy_file(source, stored_path);
        }

        const auto timestamp = std::chrono::duration_cast<std::chrono::nanoseconds>(
            submission.getDate().time_since_epoch());
        std::ostringstream metadata;
        metadata << std::quoted(assignment_id.value) << '\n'
                 << std::quoted(login) << '\n'
                 << std::quoted(source.string()) << '\n'
                 << timestamp.count() << '\n';

        Artefact artefact(stored_path, SubmissionId{directory.path().filename().string()});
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
    void copyDirectory(const fs::path& source, const fs::path& destination) const {
        const auto root = fs::canonical(source);
        if (isDataDirectory(root)) {
            throw std::invalid_argument("Укажите папку с работой. Выбран каталог данных ФизBuild: " + source.string());
        }

        fs::create_directory(destination);
        for (fs::recursive_directory_iterator entry(root), end; entry != end; ++entry) {
            const auto& path = entry->path();
            const auto status = entry->symlink_status();
            const auto target = destination / path.lexically_relative(root);
            if (fs::is_directory(status)) {
                if (isDataDirectory(path)) {
                    entry.disable_recursion_pending();
                } else {
                    fs::create_directory(target);
                }
            } else if (fs::is_regular_file(status)) {
                fs::copy_file(path, target);
            }
        }
    }

    bool isDataDirectory(const fs::path& path) const {
        return fs::equivalent(path, data_directory_) || fs::equivalent(path, submissions_);
    }

    fs::path assignments_;
    fs::path submissions_;
    fs::path data_directory_;
};

}  // namespace

std::unique_ptr<FileStoringServiceI> getFileStoringService(
    const fs::path& root, const fs::path& data_directory) {
    return std::make_unique<FileStoringService>(root, data_directory);
}
