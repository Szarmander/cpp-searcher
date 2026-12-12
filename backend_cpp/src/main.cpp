#include <iostream>
#include <nlohmann/json.hpp>

int main() {
    nlohmann::json info = {
        {"app", "Searcher Backend (C++)"},
        {"status", "ok"}
    };

#ifdef _WIN32
    info["platform"] = "Windows";
#elif defined(__APPLE__)
    info["platform"] = "macOS";
#else
    info["platform"] = "Linux/POSIX";
#endif

    std::cout << info.dump(2) << '\n';
    return 0;
}
