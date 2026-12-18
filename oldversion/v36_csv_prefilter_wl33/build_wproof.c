#include <stdio.h>

int main(void)
{
    fprintf(stderr,
        "build_wproof is a compatibility stub in v36.\n"
        "The CSV-prefilter -> wl33/wl33p/wl33w/proof pipeline is in verify_carpet.c.\n"
        "Run: verify_carpet.exe rapfi_with_depth.csv --max-total-ply 33\n");
    return 2;
}
