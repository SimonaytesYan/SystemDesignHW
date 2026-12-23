#include "FileAnalysisService.hpp"

#include "LocalRecords.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace fs = std::filesystem;

namespace {

class FileAnalysisService final : public FileAnalysisServiceI {
  public:
    explicit FileAnalysisService(fs::path root) : root_(std::move(root)) {}

    BuildReport analyseArtefact(const Artefact& artefact) override {
        const auto& file = artefact.getPath();
        if (!fs::is_regular_file(file)) {
            throw std::runtime_error("Сохранённый файл недоступен: " + file.string());
        }

        const auto size = fs::file_size(file);
        const bool has_content = size != 0;
        const auto status = has_content ? BuildReport::Status::OK : BuildReport::Status::BUILD_FAILED;
        const auto details = has_content
            ? "Размер файла: " + std::to_string(size) + " байт"
            : "Файл пуст";
        BuildReport report(artefact.getSubmissionId(), status, details);

        std::ostringstream metadata;
        metadata << BuildReport::statusToStr(status) << '\n' << std::quoted(details) << '\n';
        local_records::writeAtomically(reportPath(report.getSubmissionId()), metadata.str());
        return report;
    }

    std::optional<BuildReport> getReport(const SubmissionId& submission_id) override {
        fs::create_directories(root_);
        const auto path = reportPath(submission_id);
        if (!fs::exists(path)) {
            return std::nullopt;
        }

        std::ifstream input(path);
        std::string status;
        std::string details;
        if (!(input >> status >> std::quoted(details))) {
            throw std::runtime_error("Не удалось прочитать отчёт: " + path.string());
        }
        if (status == "OK") {
            return BuildReport(submission_id, BuildReport::Status::OK, std::move(details));
        }
        if (status == "BUILD_FAILED") {
            return BuildReport(submission_id, BuildReport::Status::BUILD_FAILED, std::move(details));
        }
        throw std::runtime_error("Неизвестный статус в отчёте: " + path.string());
    }

  private:
    fs::path reportPath(const SubmissionId& submission_id) const {
        auto path = local_records::pathForId(root_, submission_id.value);
        path += ".report";
        return path;
    }

    fs::path root_;
};

}  // namespace

std::unique_ptr<FileAnalysisServiceI> getFileAnalysisService(const fs::path& root) {
    return std::make_unique<FileAnalysisService>(root);
}
