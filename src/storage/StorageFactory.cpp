#include <mcpguard/storage/StorageFactory.h>

#include <mcpguard/storage/ConsoleStorage.h>
#include <mcpguard/storage/MySqlStorage.h>
#include <mcpguard/util/Logger.h>

#include <exception>
#include <memory>

namespace mcpguard::storage {

std::shared_ptr<Storage> createStorage(const config::AppConfig& config) {
    if (!config.mysql.enabled) {
        util::Logger::get()->info("MySQL storage disabled; using ConsoleStorage");
        return std::make_shared<ConsoleStorage>();
    }

#ifdef MCPGUARD_WITH_MYSQL
    try {
        return std::make_shared<MySqlStorage>(config.mysql);
    } catch (const std::exception& error) {
        util::Logger::get()->warn("MySQL storage unavailable; using ConsoleStorage: {}", error.what());
        return std::make_shared<ConsoleStorage>();
    }
#else
    util::Logger::get()->warn("MySQL client dependency is unavailable; using ConsoleStorage");
    return std::make_shared<ConsoleStorage>();
#endif
}

}  // namespace mcpguard::storage
