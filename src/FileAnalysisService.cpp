#include "FileAnalysisService.hpp"

#include "LocalRecords.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace fs = std::filesystem;

namespace {

using Status = BuildReport::Status;

struct AnalysisResult {
    Status status;
    std::string details;
};

AnalysisResult checkArtefact(const fs::path& path) {
    const auto status = fs::status(path);
    if (fs::is_regular_file(status)) {
        const auto size = fs::file_size(path);
        if (size == 0) {
            return {Status::BUILD_FAILED, "Файл пуст"};
        }
        return {Status::OK, "Размер файла: " + std::to_string(size) + " байт"};
    }
    if (fs::is_directory(status)) {
        for (const auto& entry : fs::recursive_directory_iterator(path)) {
            if (fs::is_regular_file(entry.symlink_status()) && entry.file_size() > 0) {
                return {Status::OK, "В папке есть непустой файл"};
            }
        }
        return {Status::BUILD_FAILED, "В папке нет непустых файлов"};
    }
    throw std::runtime_error("Сохранённый артефакт недоступен: " + path.string());
}

class FileAnalysisService final : public FileAnalysisServiceI {
  public:
    explicit FileAnalysisService(fs::path root) : root_(std::move(root)) {}

    BuildReport analyseArtefact(const Artefact& artefact) override {
        auto [status, details] = checkArtefact(artefact.getPath());

        std::ostringstream metadata;
        metadata << BuildReport::statusToStr(status) << '\n' << std::quoted(details) << '\n';
        const auto submission_id = artefact.getSubmissionId();
        BuildReport report(submission_id, status, std::move(details));
        local_records::writeAtomically(reportPath(submission_id), metadata.str());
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
