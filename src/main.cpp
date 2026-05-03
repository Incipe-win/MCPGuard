#include <mcpguard/cli/Application.h>

int main(int argc, char** argv) {
    return mcpguard::cli::Application(argc, argv).run();
}
