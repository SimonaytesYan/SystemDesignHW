#include "CLI.hpp"
#include "Orchestrator.hpp"

#include <iostream>

int main(int argc, char* argv[]) {
    if (argc > 2 || (argc == 2 && argv[1][0] == '\0')) {
        std::cerr << "Использование: fizbuild [каталог данных]\n";
        return 2;
    }

    auto orchestrator = argc == 2 ? getOrchestrator(argv[1]) : getOrchestrator();
    ComandLineInterface cli(*orchestrator);

    cli.run();
}
