#include "Orchestrator.hpp"
#include "TestSupport.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

using Status = BuildReport::Status;
using test::require;
using test::requireThrows;

class StoreMock final : public FileStoringServiceI {
  public:
    std::function<Artefact(const Submission&)> onSubmit;
    std::function<std::vector<Submission>()> onListSubmissions;

    Artefact storeSubmission(const Submission& submission) override {
        require(static_cast<bool>(onSubmit), "Unexpected Store.storeSubmission call");
        return onSubmit(submission);
    }

    void storeAssignment(const Assignment&) override {
        throw std::logic_error("Unexpected Store.storeAssignment call");
    }

    std::vector<Submission> getSubmissionList() override {
        require(static_cast<bool>(onListSubmissions), "Unexpected Store.getSubmissionList call");
        return onListSubmissions();
    }

    std::vector<Assignment> getAssignmentList() override {
        throw std::logic_error("Unexpected Store.getAssignmentList call");
    }
};

class AnalyzeMock final : public FileAnalysisServiceI {
  public:
    std::function<BuildReport(const Artefact&)> onAnalyze;
    std::function<std::optional<BuildReport>(const SubmissionId&)> onGetReport;

    BuildReport analyseArtefact(const Artefact& artefact) override {
        require(static_cast<bool>(onAnalyze), "Unexpected Analyze.analyseArtefact call");
        return onAnalyze(artefact);
    }

    std::optional<BuildReport> getReport(const SubmissionId& submission_id) override {
        require(static_cast<bool>(onGetReport), "Unexpected Analyze.getReport call");
        return onGetReport(submission_id);
    }
};

struct Fixture {
    Fixture() {
        auto store_mock = std::make_unique<StoreMock>();
        auto analyze_mock = std::make_unique<AnalyzeMock>();
        store = store_mock.get();
        analyze = analyze_mock.get();
        orchestrator = getOrchestrator(std::move(store_mock), std::move(analyze_mock));
    }

    StoreMock* store;
    AnalyzeMock* analyze;
    std::unique_ptr<OrchestratorI> orchestrator;
};

Submission makeSubmission(AssignmentId assignment_id, SubmissionId submission_id = {}) {
    return SubmissionBuilder()
        .setAssignmentId(std::move(assignment_id))
        .setSubmissionId(std::move(submission_id))
        .setStudentLogin("student")
        .getOriginFilePath("original-work.zip")
        .buildSubmission();
}

void submitSuccess() {
    int store_calls = 0;
    int analyze_calls = 0;
    Fixture fixture;
    fixture.store->onSubmit = [&](const Submission& submission) {
        ++store_calls;
        require(submission.getAssignmentId().value == "assignment-1", "Store received the wrong assignment");
        require(submission.getStudentLogin() == "student", "Store received the wrong login");
        require(submission.getOriginFilePath() == "original-work.zip", "Store received the wrong source");
        return Artefact("stored-artifact", {"submission-1"});
    };
    fixture.analyze->onAnalyze = [&](const Artefact& artefact) {
        ++analyze_calls;
        require(store_calls == 1, "Analyze must run after Store");
        require(artefact.getPath() == "stored-artifact", "Analyze received the wrong file");
        require(artefact.getSubmissionId().value == "submission-1", "Analyze received the wrong submission ID");
        return BuildReport(artefact.getSubmissionId(), Status::OK, "checked");
    };

    const auto report = fixture.orchestrator->submitWork(makeSubmission({"assignment-1"}));
    require(store_calls == 1 && analyze_calls == 1, "Expected exactly one call to each service");
    require(report.getSubmissionId().value == "submission-1", "Facade returned the wrong submission ID");
    require(report.getStatus() == Status::OK && report.getDetails() == "checked",
            "Facade did not return the analysis result");
}

void submitStoreUnavailable() {
    int analyze_calls = 0;
    Fixture fixture;
    fixture.store->onSubmit = [](const Submission&) -> Artefact {
        throw std::runtime_error("store offline");
    };
    fixture.analyze->onAnalyze = [&](const Artefact& artefact) {
        ++analyze_calls;
        return BuildReport(artefact.getSubmissionId(), Status::OK);
    };

    requireThrows<std::runtime_error>(
        [&] { fixture.orchestrator->submitWork(makeSubmission({"assignment-1"})); }, "store offline");
    require(analyze_calls == 0, "Analyze must not run when Store fails to save the submission");
}

void submitAnalyzeUnavailable() {
    int store_calls = 0;
    int analyze_calls = 0;
    Fixture fixture;
    fixture.store->onSubmit = [&](const Submission&) {
        ++store_calls;
        return Artefact("stored-artifact", {"submission-1"});
    };
    fixture.analyze->onAnalyze = [&](const Artefact&) -> BuildReport {
        ++analyze_calls;
        require(store_calls == 1, "Submission must be saved before analysis");
        throw std::runtime_error("analyze offline");
    };

    const auto report = fixture.orchestrator->submitWork(makeSubmission({"assignment-1"}));
    require(store_calls == 1 && analyze_calls == 1, "Expected one saved submission and one analysis attempt");
    require(report.getSubmissionId().value == "submission-1", "Unavailable report lost the saved submission ID");
    require(report.getStatus() == Status::ANALYSE_UNACCESSABLE && !report.isSuccessful(),
            "Facade did not report unavailable analysis");
    require(report.getDetails().find("analyze offline") != std::string::npos, "Facade lost the cause of the failure");
}

void summaryMatchingReports() {
    std::vector<std::string> requested_ids;
    Fixture fixture;
    fixture.store->onListSubmissions = [] {
        return std::vector{
            makeSubmission({"assignment-1"}, {"completed"}),
            makeSubmission({"assignment-2"}, {"other-assignment"}),
            makeSubmission({"assignment-1"}, {"without-report"}),
        };
    };
    fixture.analyze->onGetReport = [&](const SubmissionId& id) -> std::optional<BuildReport> {
        requested_ids.push_back(id.value);
        if (id.value == "completed") {
            return BuildReport(id, Status::BUILD_FAILED, "empty file");
        }
        return std::nullopt;
    };

    const auto summary = fixture.orchestrator->getSummary(Assignment("Lab", {"assignment-1"}));
    require(requested_ids == std::vector<std::string>{"completed", "without-report"},
            "Facade queried the wrong submission IDs");
    require(summary.size() == 2, "Summary did not include both submissions for the assignment");
    require(summary[0].submission.getStudentLogin() == "student", "Summary lost the student login");
    require(summary[0].report.getStatus() == Status::BUILD_FAILED && summary[0].report.getDetails() == "empty file",
            "Summary did not preserve the saved report");
    require(summary[1].submission.getSubmissionId().value == "without-report", "Summary lost the unchecked submission");
    require(summary[1].report.getStatus() == Status::ANALYSE_UNACCESSABLE, "Missing report status was not shown");
}

void summaryStoreUnavailable() {
    int report_lookups = 0;
    Fixture fixture;
    fixture.store->onListSubmissions = []() -> std::vector<Submission> {
        throw std::runtime_error("store offline");
    };
    fixture.analyze->onGetReport = [&](const SubmissionId&) -> std::optional<BuildReport> {
        ++report_lookups;
        return std::nullopt;
    };

    requireThrows<std::runtime_error>(
        [&] { fixture.orchestrator->getSummary(Assignment("Lab", {"assignment-1"})); }, "store offline");
    require(report_lookups == 0, "Facade must not load reports when Store cannot list submissions");
}

void summaryAnalyzeUnavailable() {
    Fixture fixture;
    fixture.store->onListSubmissions = [] {
        return std::vector{
            makeSubmission({"assignment-1"}, {"report-offline"}),
            makeSubmission({"assignment-1"}, {"report-available"}),
        };
    };
    fixture.analyze->onGetReport = [](const SubmissionId& id) -> std::optional<BuildReport> {
        if (id.value == "report-offline") {
            throw std::runtime_error("analyze offline");
        }
        return BuildReport(id, Status::OK);
    };

    const auto summary = fixture.orchestrator->getSummary(Assignment("Lab", {"assignment-1"}));
    require(summary.size() == 2, "One failed report lookup must not hide any submission");
    require(summary[0].submission.getSubmissionId().value == "report-offline", "Summary lost the affected submission");
    require(summary[0].report.getStatus() == Status::ANALYSE_UNACCESSABLE, "Summary omitted the analysis failure status");
    require(summary[0].report.getDetails().find("analyze offline") != std::string::npos, "Summary lost the error cause");
    require(summary[1].report.isSuccessful(), "Summary lost the report available after the failed lookup");
}

}  // namespace

int main(int argc, char* argv[]) {
    return test::run(argc, argv, {
        {"submit_success", submitSuccess},
        {"submit_store_unavailable", submitStoreUnavailable},
        {"submit_analyze_unavailable", submitAnalyzeUnavailable},
        {"summary_matching_reports", summaryMatchingReports},
        {"summary_store_unavailable", summaryStoreUnavailable},
        {"summary_analyze_unavailable", summaryAnalyzeUnavailable},
    });
}
