#include <iostream>
#include <unistd.h>

int main() {
    std::cout << "[TECHNIK] PID: " << getpid() << '\n';
    std::cout << "[TECHNIK] Uruchomiono program.\n";
    return 0;
}
