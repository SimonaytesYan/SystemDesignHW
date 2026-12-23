#include "Orchestrator.hpp"

#include <stdexcept>
#include <utility>

namespace {

class Orchestrator final : public OrchestratorI {
  public:
    Orchestrator(std::unique_ptr<FileStoringServiceI> store,
                 std::unique_ptr<FileAnalysisServiceI> analysis)
        : store_(std::move(store)), analysis_(std::move(analysis)) {
        if (!store_ || !analysis_) {
            throw std::invalid_argument("Фасаду требуются Store и Analyze");
        }
    }

    BuildReport submitWork(Submission&& submission) override {
        const auto artefact = store_->storeSubmission(submission);
        try {
            return analysis_->analyseArtefact(artefact);
        } catch (const std::runtime_error& error) {
            return BuildReport(artefact.getSubmissionId(), BuildReport::Status::ANALYSE_UNACCESSABLE,
                               std::string("Работа сохранена. Проверка недоступна: ") + error.what());
        }
    }

    std::vector<SubmissionSummary> getSummary(const Assignment& assignment) override {
        const auto assignment_id = assignment.getId();
        std::vector<SubmissionSummary> summary;
        for (auto& submission : store_->getSubmissionList()) {
            if (submission.getAssignmentId().value == assignment_id.value) {
                auto report = loadReport(submission.getSubmissionId());
                summary.push_back({std::move(submission), std::move(report)});
            }
        }
        return summary;
    }

    void addAssignment(Assignment&& assignment) override {
        store_->storeAssignment(assignment);
    }

    std::vector<Assignment> getAssignmentList() override {
        return store_->getAssignmentList();
    }

  private:
    BuildReport loadReport(const SubmissionId& submission_id) {
        try {
            if (auto report = analysis_->getReport(submission_id)) {
                return std::move(*report);
            }
        } catch (const std::runtime_error& error) {
            return BuildReport(submission_id, BuildReport::Status::ANALYSE_UNACCESSABLE,
                               std::string("Не удалось получить отчёт: ") + error.what());
        }
        return BuildReport(submission_id, BuildReport::Status::ANALYSE_UNACCESSABLE,
                           "Сохранённого отчёта пока нет");
    }

    std::unique_ptr<FileStoringServiceI> store_;
    std::unique_ptr<FileAnalysisServiceI> analysis_;
};

}  // namespace

std::unique_ptr<OrchestratorI> getOrchestrator(const std::filesystem::path& data_directory) {
    return getOrchestrator(getFileStoringService(data_directory / "store", data_directory),
                           getFileAnalysisService(data_directory / "reports"));
}

std::unique_ptr<OrchestratorI> getOrchestrator(
    std::unique_ptr<FileStoringServiceI> store,
    std::unique_ptr<FileAnalysisServiceI> analysis) {
    return std::make_unique<Orchestrator>(std::move(store), std::move(analysis));
}
