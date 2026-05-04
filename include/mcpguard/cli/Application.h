#pragma once

#include <mcpguard/config/ConfigLoader.h>

#include <string>
#include <vector>

namespace mcpguard::cli {

class Application {
public:
    Application(int argc, char** argv);

    int run();

private:
    void initialize();
    int printVersion() const;
    int printHelp() const;
    int parseJsonFile() const;
    int checkPolicyFile() const;
    int scanSecretFile() const;
    int runProxy() const;
    int printUnknownCommand(const std::string& command) const;

    std::vector<std::string> arguments_;
    config::AppConfig config_;
};

}  // namespace mcpguard::cli
