#include "BuildReport.hpp"
#include "FileAnalysisService.hpp"
#include "FileStoringService.hpp"
#include "Orchestrator.hpp"
#include "Submission.hpp"
#include "TestSupport.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using Status = BuildReport::Status;
using test::require;
using test::requireThrows;

class TemporaryDirectory {
  public:
    TemporaryDirectory() {
        const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto root = fs::temp_directory_path();
        const auto prefix = "fizbuild-test-" + std::to_string(timestamp) + "-";
        for (unsigned attempt = 0; ; ++attempt) {
            path = root / (prefix + std::to_string(attempt));
            if (fs::create_directory(path)) {
                break;
            }
        }
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    ~TemporaryDirectory() {
        std::error_code error;
        fs::remove_all(path, error);
    }

    fs::path path;
};

void writeFile(const fs::path& path, std::string_view contents) {
    std::ofstream file(path, std::ios::binary);
    file << contents;
    file.close();
    require(static_cast<bool>(file), "Could not write test file");
}

void submissionBuilder() {
    const auto date = std::chrono::system_clock::time_point(std::chrono::seconds(12345));
    const auto submission = SubmissionBuilder()
        .setAssignmentId({"assignment-1"})
        .setSubmissionId({"submission-1"})
        .setStudentLogin("student")
        .getOriginFilePath("student work.zip")
        .getDate(date)
        .buildSubmission();

    require(submission.getAssignmentId().value == "assignment-1", "Unexpected assignment ID");
    require(submission.getSubmissionId().value == "submission-1", "Unexpected submission ID");
    require(submission.getStudentLogin() == "student", "Unexpected student login");
    require(submission.getOriginFilePath() == "student work.zip", "Unexpected file path");
    require(submission.getDate() == date, "Unexpected submission date");
}

void reportStatus() {
    BuildReport report({"submission-1"}, Status::ANALYSE_UNACCESSABLE, "offline");
    require(!report.isSuccessful(), "Unavailable analysis reported success");
    require(report.getDetails() == "offline", "Missing error details");
    require(BuildReport::statusToStr(report.getStatus()) == "ANALYSIS_UNAVAILABLE",
            "Unexpected label for unavailable analysis");

    report.ok();
    require(report.isSuccessful() && report.getDetails().empty(), "Report did not reset to success");
    require(BuildReport::statusToStr(report.getStatus()) == "OK", "Unexpected success label");

    report.testsFailed();
    require(report.getStatus() == Status::BUILD_FAILED && !report.isSuccessful(),
            "Failed tests must mark the build as failed");
    require(BuildReport::statusToStr(report.getStatus()) == "BUILD_FAILED", "Unexpected failure label");
    require(report.getSubmissionId().value == "submission-1", "Report lost its submission ID");
}

void storePersistence() {
    const TemporaryDirectory directory;
    const auto root = directory.path / "store";
    const auto source = directory.path / "student work.zip";
    writeFile(source, "original payload");
    const std::string assignment_name = "Lab \"A\"";
    const std::string student_login = "student one";
    const auto date = std::chrono::system_clock::time_point(std::chrono::seconds(12345));

    auto store = getFileStoringService(root);
    store->storeAssignment(Assignment(assignment_name));
    auto assignments = store->getAssignmentList();
    require(assignments.size() == 1, "Expected one assignment");
    const auto assignment_id = assignments.front().getId();
    require(!assignment_id.value.empty(), "Store did not assign an ID");

    const auto artefact = store->storeSubmission(SubmissionBuilder()
        .setAssignmentId(assignment_id)
        .setStudentLogin(student_login)
        .getOriginFilePath(source)
        .getDate(date)
        .buildSubmission());
    fs::remove(source);
    std::ifstream saved_file(artefact.getPath(), std::ios::binary);
    std::string saved_contents;
    std::getline(saved_file, saved_contents);
    require(saved_contents == "original payload", "Stored artifact does not contain the original file");

    store = getFileStoringService(root);
    assignments = store->getAssignmentList();
    require(assignments.size() == 1, "Expected one persisted assignment");
    require(assignments.front().getId().value == assignment_id.value, "Assignment ID changed");
    require(assignments.front().getName() == assignment_name, "Assignment name changed");

    const auto submissions = store->getSubmissionList();
    require(submissions.size() == 1, "Expected one persisted submission");
    const auto& submission = submissions.front();
    require(submission.getSubmissionId().value == artefact.getSubmissionId().value, "Submission ID changed");
    require(submission.getAssignmentId().value == assignment_id.value, "Submission lost its assignment");
    require(submission.getStudentLogin() == student_login, "Student login changed");
    require(submission.getOriginFilePath() == source, "Original path changed");
    require(submission.getDate() == date, "Submission date changed");
}

void storeMissingFile() {
    const TemporaryDirectory directory;
    auto store = getFileStoringService(directory.path / "store");
    store->storeAssignment(Assignment("Lab"));
    const auto assignments = store->getAssignmentList();
    require(assignments.size() == 1, "Expected one assignment");
    const auto assignment_id = assignments.front().getId();
    const auto source = directory.path / "missing";
    const auto submission = SubmissionBuilder()
        .setAssignmentId(assignment_id)
        .setStudentLogin("student")
        .getOriginFilePath(source)
        .buildSubmission();

    requireThrows<std::invalid_argument>([&] { store->storeSubmission(submission); }, source.string());
    require(store->getSubmissionList().empty(), "Store recorded a submission without a file");
}

void storeDirectoryTree() {
    const TemporaryDirectory directory;
    const auto source = directory.path / "student project";
    fs::create_directories(source / "src");
    fs::create_directory(source / "empty");
    writeFile(source / "src" / "main.cpp", "original code");
    writeFile(source / "notes.txt", "notes");

    auto store = getFileStoringService(directory.path / "store");
    store->storeAssignment(Assignment("Lab"));
    const auto assignments = store->getAssignmentList();
    require(assignments.size() == 1, "Expected one assignment");
    const auto artefact = store->storeSubmission(SubmissionBuilder()
        .setAssignmentId(assignments.front().getId())
        .setStudentLogin("student")
        .getOriginFilePath(source)
        .buildSubmission());

    fs::remove_all(source);
    const auto& saved = artefact.getPath();
    require(fs::is_regular_file(saved / "notes.txt"), "Stored folder lost its top-level file");
    require(fs::is_directory(saved / "empty"), "Stored folder lost its empty subdirectory");
    std::ifstream saved_file(saved / "src" / "main.cpp");
    std::string contents;
    std::getline(saved_file, contents);
    require(contents == "original code", "Stored folder lost its nested file contents");

    const auto submissions = store->getSubmissionList();
    require(submissions.size() == 1 && submissions.front().getOriginFilePath() == source,
            "Store did not record the original directory path");
}

void submitDirectoryWithDataDirectory() {
    const TemporaryDirectory directory;
    const auto data_directory = directory.path / "application data";
    writeFile(directory.path / "solution.txt", "solution");

    auto orchestrator = getOrchestrator(data_directory);
    orchestrator->addAssignment(Assignment("Lab"));
    const auto assignments = orchestrator->getAssignmentList();
    require(assignments.size() == 1, "Expected one assignment");
    fs::create_directory(data_directory / "reports");
    writeFile(data_directory / "reports" / "previous.report", "other student's report");

    const auto report = orchestrator->submitWork(SubmissionBuilder()
        .setAssignmentId(assignments.front().getId())
        .setStudentLogin("student")
        .getOriginFilePath(directory.path)
        .buildSubmission());
    require(report.isSuccessful(), "Submitting the parent of the data directory failed");
    const auto stored = data_directory / "store" / "submissions" / report.getSubmissionId().value / "artifact";
    require(fs::is_regular_file(stored / "solution.txt"), "Stored folder lost the original file");
    require(!fs::exists(stored / data_directory.filename()), "Submission included FizBuild's data directory");

    orchestrator = getOrchestrator(data_directory);
    const auto summary = orchestrator->getSummary(assignments.front());
    require(summary.size() == 1 && summary.front().report.isSuccessful(),
            "Folder report is missing from the summary after reopening the application");
}

void analyzeFileSizes() {
    const TemporaryDirectory directory;
    const auto root = directory.path / "reports";
    const auto source = directory.path / "solution";
    const auto empty = directory.path / "empty";
    writeFile(source, "hello");
    writeFile(empty, "");

    auto analysis = getFileAnalysisService(root);
    const auto passed = analysis->analyseArtefact(Artefact(source, {"valid"}));
    const auto failed = analysis->analyseArtefact(Artefact(empty, {"empty"}));
    require(passed.getStatus() == Status::OK && passed.isSuccessful(), "Nonempty file did not pass");
    require(failed.getStatus() == Status::BUILD_FAILED && !failed.isSuccessful(), "Empty file passed");

    analysis = getFileAnalysisService(root);
    const auto saved_passed = analysis->getReport({"valid"});
    const auto saved_failed = analysis->getReport({"empty"});
    require(saved_passed && saved_passed->getStatus() == Status::OK
                && saved_passed->getDetails() == passed.getDetails(), "Success report was not persisted");
    require(saved_failed && saved_failed->getStatus() == Status::BUILD_FAILED
                && saved_failed->getDetails() == failed.getDetails(), "Failure report was not persisted");
    require(!analysis->getReport({"missing"}), "Expected no report for an unknown submission");
}

void analyzeDirectories() {
    const TemporaryDirectory directory;
    const auto empty = directory.path / "empty";
    const auto empty_files = directory.path / "empty-files";
    const auto solution = directory.path / "solution";
    fs::create_directory(empty);
    fs::create_directories(empty_files / "nested");
    fs::create_directories(solution / "nested");
    writeFile(empty_files / "nested" / "blank.txt", "");
    writeFile(solution / "nested" / "main.cpp", "hello");

    auto analysis = getFileAnalysisService(directory.path / "reports");
    require(analysis->analyseArtefact(Artefact(empty, {"empty-directory"})).getStatus() == Status::BUILD_FAILED,
            "Empty folder passed");
    require(analysis->analyseArtefact(Artefact(empty_files, {"empty-files"})).getStatus() == Status::BUILD_FAILED,
            "Folder with only empty files passed");
    require(analysis->analyseArtefact(Artefact(solution, {"solution"})).isSuccessful(),
            "Folder with a nested nonempty file did not pass");
}

}  // namespace

int main(int argc, char* argv[]) {
    return test::run(argc, argv, {
        {"submission_builder", submissionBuilder},
        {"report_status", reportStatus},
        {"store_persistence", storePersistence},
        {"store_missing_file", storeMissingFile},
        {"store_directory_tree", storeDirectoryTree},
        {"submit_directory_with_data_directory", submitDirectoryWithDataDirectory},
        {"analyze_file_sizes", analyzeFileSizes},
        {"analyze_directories", analyzeDirectories},
    });
}
