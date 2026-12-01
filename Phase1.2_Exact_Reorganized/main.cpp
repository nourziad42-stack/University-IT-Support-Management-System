#include <cstdlib>
#include <ctime>
#include "Project.h"

// Optional: pass a number as the first argument to repeat the same random run.
int main(int argc, char* argv[]) {
    unsigned seed = (argc > 1) ? (unsigned)atoi(argv[1]) : (unsigned)time(nullptr);
    srand(seed);

    Organizer org;
    org.run();
    return 0;
}
