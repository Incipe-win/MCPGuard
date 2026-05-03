#pragma once

#ifndef MCPGUARD_VERSION
#define MCPGUARD_VERSION "0.1.0"
#endif

namespace mcpguard {

inline constexpr const char* version() noexcept {
    return MCPGUARD_VERSION;
}

}  // namespace mcpguard
