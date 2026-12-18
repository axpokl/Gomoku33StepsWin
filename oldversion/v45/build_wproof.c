#include <stdio.h>

int main(void)
{
    fprintf(stderr,
        "build_wproof is a compatibility stub in v43.\n"
        "The CSV-filter, wl33w rebuild, iterative pruning, and proof pipeline is in verify_carpet.c.\n"
        "Run: verify_carpet.exe --prune-wl33w-tree wl33w.tree --max-total-ply 33 --proof-after\n");
    return 2;
}
