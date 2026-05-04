#pragma once

#include <mcpguard/config/ConfigLoader.h>
#include <mcpguard/storage/Storage.h>

#include <memory>

namespace mcpguard::storage {

std::shared_ptr<Storage> createStorage(const config::AppConfig& config);

}  // namespace mcpguard::storage
