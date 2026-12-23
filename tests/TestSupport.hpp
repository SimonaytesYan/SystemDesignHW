#pragma once

#include <exception>
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace test {

inline void require(bool condition, std::string_view message) {
    if (!condition) {
        throw std::logic_error(std::string(message));
    }
}

template <typename Error, typename Function>
void requireThrows(Function function, std::string_view message_fragment) {
    try {
        function();
    } catch (const Error& error) {
        require(std::string_view(error.what()).find(message_fragment) != std::string_view::npos,
                std::string("Unexpected error message: ") + error.what());
        return;
    }
    throw std::logic_error("Expected an exception");
}

using Case = std::pair<std::string_view, void (*)()>;

inline int run(int argc, char* argv[], std::initializer_list<Case> cases) {
    if (argc != 2) {
        std::cerr << "Pass one test case name\n";
        return 2;
    }
    for (const auto& [name, function] : cases) {
        if (name == argv[1]) {
            try {
                function();
                return 0;
            } catch (const std::exception& error) {
                std::cerr << name << ": " << error.what() << '\n';
                return 1;
            }
        }
    }
    std::cerr << "Unknown test case: " << argv[1] << '\n';
    return 2;
}

}  // namespace test
