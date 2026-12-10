#include "offline_accounts.hpp"

#include "secure_store.hpp"
#include "util.hpp"

#include <nlohmann/json.hpp>

#include <fstream>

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
    const auto text = unprotectFromFile(file);
    if (!text) return {};
    return accountsFromJson(*text);
}

bool saveOfflineAccounts(const std::filesystem::path& file, const std::vector<OfflineAccount>& accounts) {
    return protectToFile(file, accountsJson(accounts));
}

std::string newOfflineUuid() {
    return randomHex(16);
}

}  // namespace launcher
