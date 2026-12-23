#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace local_records {

class PendingDirectory {
  public:
    explicit PendingDirectory(const std::filesystem::path& parent);
    ~PendingDirectory();

    PendingDirectory(const PendingDirectory&) = delete;
    PendingDirectory& operator=(const PendingDirectory&) = delete;

    const std::filesystem::path& path() const;
    void keep();

  private:
    std::filesystem::path path_;
    bool keep_ = false;
};

std::filesystem::path pathForId(const std::filesystem::path& root, const std::string& id);
std::vector<std::filesystem::path> metadataFiles(const std::filesystem::path& root);
void writeAtomically(const std::filesystem::path& destination, const std::string& data);

}  // namespace local_records
