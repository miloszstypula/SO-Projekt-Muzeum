#include <iostream>
#include <unistd.h>

int main() {
    std::cout << "Systemy Operacyjne - Temat 3: Muzeum\n";
    std::cout << "[DYREKTOR] PID: " << getpid() << '\n';
    std::cout << "[DYREKTOR] Uruchomiono program.\n";

    return 0;
}
