#include "Orchestrator.hpp"
#include "CLI.hpp"

int main() {
    std::unique_ptr<OrchestratorI> orchestrator = getOrchestrator();
    ComandLineInterface cli(*orchestrator);

    cli.run();
}