#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file_compression.h"
#include "file_io.h"

int main(){

    const char *original =
        "test_data/real_world/Tasks.xlsx";

    const char *archive =
        "test_data/real_world/tasks_excel.cmp";

    const char *restored =
        "test_data/real_world/tasks_excel_restored.xlsx";

    printf("\n\n====================================\n");
    printf(" REAL-WORLD XLSX COMPRESSION TEST\n");
    printf("====================================\n");

    /* Step 1: Compress the Word document. */

    printf("\n[1] Compressing original XLSX file...\n");

    if (compress_file_to_archive(original, archive, 64) != 0)
    {
        printf("FAIL: Compression failed.\n");
        return 1;
    }

    /* Step 2: Decompress the archive. */

    printf("\n[2] Decompressing archive...\n");

    if (decompress_archive_to_file(archive, restored) != 0)
    {
        printf("FAIL: Decompression failed.\n");
        return 1;
    }

    /* Step 3: Read both files. */

    FileBuffer original_data = {NULL, 0};
    FileBuffer restored_data = {NULL, 0};

    if (read_file(original, &original_data) != 0 ||
        read_file(restored, &restored_data) != 0)
    {
        printf("FAIL: Could not read files.\n");

        free_file_buffer(&original_data);
        free_file_buffer(&restored_data);

        return 1;
    }

    /* Step 4: Compare byte-for-byte. */

    printf("\n[3] Comparing original and restored files...\n");

    if (original_data.size != restored_data.size ||
        memcmp(original_data.data,
               restored_data.data,
               original_data.size) != 0)
    {
        printf("\n\nFAIL: Files are different.\n");

        free_file_buffer(&original_data);
        free_file_buffer(&restored_data);

        return 1;
    }

    printf("\n\nPASS: DOCX files are IDENTICAL byte-for-byte!\n");

    printf("\nOriginal size: %zu bytes\n", original_data.size);
    printf("Restored size: %zu bytes\n", restored_data.size);

    free_file_buffer(&original_data);
    free_file_buffer(&restored_data);

    printf("\n====================================\n");
    printf(" XLSX TEST COMPLETED SUCCESSFULLY\n");
    printf("====================================\n");

    return 0;
}
 