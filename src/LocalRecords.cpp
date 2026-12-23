#include "LocalRecords.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <stdexcept>
#include <system_error>

namespace fs = std::filesystem;

namespace local_records {
namespace {

fs::path reserveDirectory(const fs::path& parent) {
    fs::create_directories(parent);
    const auto timestamp = std::chrono::system_clock::now().time_since_epoch().count();
    const std::string prefix = std::to_string(timestamp);
    auto directory = parent / prefix;
    for (unsigned attempt = 1; !fs::create_directory(directory); ++attempt) {
        directory = parent / (prefix + "-" + std::to_string(attempt));
    }
    return directory;
}

}  // namespace

PendingDirectory::PendingDirectory(const fs::path& parent) : path_(reserveDirectory(parent)) {}

PendingDirectory::~PendingDirectory() {
    if (!keep_) {
        std::error_code error;
        fs::remove_all(path_, error);
    }
}

const fs::path& PendingDirectory::path() const {
    return path_;
}

void PendingDirectory::keep() {
    keep_ = true;
}

fs::path pathForId(const fs::path& root, const std::string& id) {
    constexpr char valid_characters[] =
        "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-_";
    if (id.empty() || id.find_first_not_of(valid_characters) != std::string::npos) {
        throw std::invalid_argument("Некорректный идентификатор: " + id);
    }
    return root / id;
}

std::vector<fs::path> metadataFiles(const fs::path& root) {
    fs::create_directories(root);
    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(root)) {
        const auto metadata = entry.path() / "metadata";
        if (entry.is_directory() && fs::is_regular_file(metadata)) {
            files.push_back(metadata);
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

void writeAtomically(const fs::path& destination, const std::string& data) {
    PendingDirectory staging(destination.parent_path());
    const auto temporary = staging.path() / "record";
    std::ofstream output(temporary, std::ios::binary);
    output << data;
    output.close();
    if (!output) {
        throw std::runtime_error("Не удалось записать файл: " + destination.string());
    }
    fs::rename(temporary, destination);
}

}  // namespace local_records
