#include "include/ownsh.h"
#include <stdlib.h>

int main(int argc, char **argv) {

    ownsh_init();
    
    ownsh_loop();

    return EXIT_SUCCESS;
}
