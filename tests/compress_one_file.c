#include <stdio.h>
#include "file_compression.h"

int main(){
    const char *input =
        "/mnt/c/Users/alhas/Desktop/compress_me.txt";

    const char *output = "compress_me.cmp";

    if (compress_file_to_archive(input, output, 64) != 0)
    {
        printf("Compression failed.\n");
        return 1;
    }

    printf("\nSUCCESS: Windows text file compressed!\n");
    return 0;
}
