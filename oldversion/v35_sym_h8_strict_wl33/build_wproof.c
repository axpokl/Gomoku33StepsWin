#include <stdio.h>

int main(void)
{
    fprintf(stderr,
        "build_wproof is a compatibility stub in v34.\n"
        "The H8/WL/WL33/WL33P/WL33W/proof pipeline is merged into verify_carpet.c.\n"
        "No wl33ws files are written in v34.\n"
        "Run: verify_carpet.exe rapfi_with_depth.csv --max-total-ply 33\n");
    return 2;
}
