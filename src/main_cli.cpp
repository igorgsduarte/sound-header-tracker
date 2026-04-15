#include "app/Bootstrap.h"

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

void handleSignal(int /*sig*/) {
    sht::requestBootstrapStop();
}

void printUsage(const char* argv0) {
    std::fprintf(stdout,
                 "Usage: %s [--validate-only] [--describe-runtime] [config.json]\n",
                 argv0);
}

sht::BootstrapOptions parseArgs(int argc, char* argv[]) {
    sht::BootstrapOptions options;
    options.guiFirst = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--validate-only") {
            options.validateOnly = true;
            continue;
        }
        if (arg == "--describe-runtime") {
            options.describeRuntime = true;
            continue;
        }
        if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            std::exit(0);
        }
        options.configPath = arg;
    }
    return options;
}

} // namespace

int main(int argc, char* argv[]) {
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    const sht::BootstrapOptions options = parseArgs(argc, argv);
    return sht::runBootstrap(options);
}

