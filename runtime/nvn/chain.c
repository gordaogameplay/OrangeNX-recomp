#include "nvn/chain.h"
int g_chain;
__attribute__((constructor)) static void chain_ctor(void) {
    const char *e = getenv("LARECOMP_CHAIN");
    g_chain = (e && atoi(e) != 0);
}
