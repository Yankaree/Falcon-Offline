#include "offline_accounts.hpp"

#include "util.hpp"

#include <nlohmann/json.hpp>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <fstream>
#include <system_error>

namespace launcher {

namespace {

constexpr int kOfflineAccountsVersion = 1;

std::string accountsJson(const std::vector<OfflineAccount>& accounts) {
    nlohmann::json out = nlohmann::json::array();
    for (const OfflineAccount& a : accounts) {
        out.push_back(nlohmann::json{{"name", a.name}, {"uuid", a.uuid}, {"createdAt", a.createdAt}, {"lastUsed", a.lastUsed}});
    }
    return out.dump();
}

std::vector<OfflineAccount> accountsFromJson(const std::string& text) {
    std::vector<OfflineAccount> out;
    const nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
    if (!j.is_array()) return out;
    for (const nlohmann::json& entry : j) {
        if (!entry.is_object()) continue;
        OfflineAccount a;
        a.name = entry.value("name", std::string());
        a.uuid = entry.value("uuid", std::string());
        a.createdAt = entry.value("createdAt", static_cast<std::int64_t>(0));
        a.lastUsed = entry.value("lastUsed", static_cast<std::int64_t>(0));
        if (!a.name.empty() && !a.uuid.empty()) out.push_back(a);
    }
    return out;
}

}  // namespace

std::vector<OfflineAccount> loadOfflineAccounts(const std::filesystem::path& file) {
    std::string text;
    if (!readFile(file, text)) return {};
    return accountsFromJson(text);
}

bool saveOfflineAccounts(const std::filesystem::path& file, const std::vector<OfflineAccount>& accounts) {
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    std::filesystem::path temp = file;
    temp += ".tmp";
#ifdef _WIN32
    // Windows: rely on the OS file permissions of the launcher data folder.
    // writeFileAtomic handles flush + atomic rename for durability.
    if (!writeFileAtomic(temp, accountsJson(accounts))) return false;
    std::error_code ec2;
    std::filesystem::rename(temp, file, ec2);
    if (ec2) {
        std::filesystem::remove(temp, ec2);
        return false;
    }
    return true;
#else
    // POSIX: mode 0600, atomic temp+rename — same pattern as secure_store on Linux.
    const int descriptor = ::open(temp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (descriptor < 0) return false;
    const std::string data = accountsJson(accounts);
    std::size_t written = 0;
    bool ok = true;
    while (ok && written < data.size()) {
        const ssize_t n = ::write(descriptor, data.data() + written, data.size() - written);
        if (n <= 0) ok = false;
        else written += static_cast<std::size_t>(n);
    }
    ok = ok && ::fsync(descriptor) == 0;
    ::close(descriptor);
    if (ok) std::filesystem::rename(temp, file, ec);
    if (!ok || ec) {
        std::filesystem::remove(temp, ec);
        return false;
    }
    return true;
#endif
}

std::string newOfflineUuid() {
    return randomHex(16);
}

}  // namespace launcher
