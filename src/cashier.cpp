#include <iostream>
#include <unistd.h>

int main() {
    std::cout << "[KASJER] PID: " << getpid() << '\n';
    std::cout << "[KASJER] Uruchomiono program.\n";
    return 0;
}
