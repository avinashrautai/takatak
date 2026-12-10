#include "engine.hpp"
#include <iostream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    taktak::Engine engine;
    for (int i=1; i<argc; ++i) {
        const std::string arg=argv[i];
        if (arg=="--western") engine.set_digits(taktak::Digits::Western);
        else if (arg=="--english") engine.set_mode(taktak::Mode::English);
        else { std::cerr << "Usage: taktak_cli [--western] [--english] < input.txt\n"; return 2; }
    }
    char c;
    while (std::cin.get(c)) {
        if (c=='\r') continue;
        auto update=engine.feed(c);
        if (!update.handled) { std::cerr << "Only physical ASCII key identities accepted.\n"; return 2; }
        std::cout << taktak::utf8(update.committed);
    }
    std::cout << taktak::utf8(engine.commit().committed);
}
