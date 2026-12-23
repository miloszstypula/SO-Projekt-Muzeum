#include <iostream>
#include <unistd.h>

int main() {
    std::cout << "[ZWIEDZAJACY] PID: " << getpid() << '\n';
    std::cout << "[ZWIEDZAJACY] Uruchomiono program.\n";
    return 0;
}
