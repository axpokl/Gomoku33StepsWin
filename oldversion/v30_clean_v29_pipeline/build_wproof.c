#include <stdio.h>

int main(void)
{
    fprintf(stderr,
        "build_wproof has been retired in the clean v29 pipeline.\n"
        "H8/WL/WL33 rebuilding is now merged into verify_carpet.c.\n"
        "Run: verify_carpet.exe rapfi_with_depth.csv --max-total-ply 33\n");
    return 2;
}
