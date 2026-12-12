#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file_compression.h"
#include "file_browser.h"

#define MAX_PATH 4096
#define MAX_FILES 100

/* Read a line of input. */
static int read_input(const char *prompt, char *buffer, size_t size)
{
    printf("%s", prompt);

    if (!fgets(buffer, size, stdin))
        return -1;

    if (!strchr(buffer, '\n') && !feof(stdin))
    {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF);
        return -1;
    }

    buffer[strcspn(buffer, "\n")] = '\0';

    return buffer[0] == '\0' ? -1 : 0;
}

/* Read a menu choice. */
static int read_choice(void)
{
    char input[32];
    char extra;

    if (!fgets(input, sizeof(input), stdin))
        return -1;

    int choice;

    if (sscanf(input, "%d %c", &choice, &extra) != 1)
        return -1;

    return choice;
}

/* Select a file using the browser. */
static int select_file(char *path)
{
    printf("\nNavigate to the file you want.\n");

    if (file_browser_select(".", BROWSER_FILE,
                            path, MAX_PATH) != 0)
    {
        printf("File selection cancelled.\n");
        return -1;
    }

    printf("\nSelected file: %s\n", path);
    return 0;
}

/* Select a directory using the browser. */
static int select_directory(char *path)
{
    printf("\nNavigate to the directory you want.\n");
    printf("Press S to select the current directory.\n");

    if (file_browser_select(".", BROWSER_DIRECTORY,
                            path, MAX_PATH) != 0)
    {
        printf("Directory selection cancelled.\n");
        return -1;
    }

    printf("\nSelected directory: %s\n", path);
    return 0;
}

/* Combine a directory and a filename. */
static int make_output_path(
    const char *directory,
    const char *filename,
    char *output,
    size_t output_size)
{
    if (strchr(filename, '/') ||
        strcmp(filename, ".") == 0 ||
        strcmp(filename, "..") == 0)
        return -1;

    int length = snprintf(output, output_size,
                          "%s/%s", directory, filename);

    return length < 0 || (size_t)length >= output_size
           ? -1 : 0;
}

/* Select compression level. */
static size_t select_compression_level(void)
{
    printf("\nSelect Compression Level:\n");
    printf("1. Low\n");
    printf("2. Standard\n");
    printf("3. High\n");
    printf("Choice: ");

    switch (read_choice())
    {
        case 1: return 4;
        case 2: return 16;
        case 3: return 64;

        default:
            printf("Invalid choice. Using Standard.\n");
            return 16;
    }
}

/* Choose where to save a compressed archive. */
static int select_archive_destination(char *archive_path)
{
    char directory[MAX_PATH];
    char filename[MAX_PATH];

    if (select_directory(directory) != 0)
        return -1;

    if (read_input("Enter archive filename (e.g. output.cmp): ",
                   filename, sizeof(filename)) != 0)
        return -1;

    if (make_output_path(directory, filename,
                         archive_path, MAX_PATH) != 0)
    {
        printf("Invalid filename or path too long.\n");
        return -1;
    }

    return 0;
}

/* Compress files or folders. */
static void compress_menu(void)
{
    printf("\n========== COMPRESS ==========\n");
    printf("1. Single File\n");
    printf("2. Multiple Files\n");
    printf("3. Entire Folder\n");
    printf("Choice: ");

    int choice = read_choice();

    if (choice < 1 || choice > 3)
    {
        printf("Invalid choice.\n");
        return;
    }

    size_t level = select_compression_level();

    char archive_path[MAX_PATH];

    if (choice == 1)
    {
        char input_path[MAX_PATH];

        if (select_file(input_path) != 0 ||
            select_archive_destination(archive_path) != 0)
            return;

        if (compress_file_to_archive(
                input_path, archive_path, level) == 0)
            printf("\nCompression successful!\n");
        else
            printf("\nCompression failed!\n");
    }
    else if (choice == 2)
    {
        char buffers[MAX_FILES][MAX_PATH];
        const char *paths[MAX_FILES];

        printf("How many files do you want to select? ");
        int count = read_choice();

        if (count < 1 || count > MAX_FILES)
        {
            printf("Invalid file count.\n");
            return;
        }

        for (int i = 0; i < count; i++)
        {
            printf("\nSelect file %d of %d:\n", i + 1, count);

            if (select_file(buffers[i]) != 0)
                return;

            paths[i] = buffers[i];
        }

        if (select_archive_destination(archive_path) != 0)
            return;

        if (compress_files_to_archive(
                paths, (size_t)count,
                archive_path, level) == 0)
            printf("\nCompression successful!\n");
        else
            printf("\nCompression failed!\n");
    }
    else
    {
        char directory[MAX_PATH];

        if (select_directory(directory) != 0 ||
            select_archive_destination(archive_path) != 0)
            return;

        if (compress_directory_to_archive(
                directory, archive_path, level) == 0)
            printf("\nFolder compression successful!\n");
        else
            printf("\nFolder compression failed!\n");
    }
}

/* Decompress an archive. */
static void decompress_menu(void)
{
    printf("\n========== DECOMPRESS ==========\n");

    char archive_path[MAX_PATH];

    if (select_file(archive_path) != 0)
        return;

    printf("\n1. Extract as a single file\n");
    printf("2. Extract archive contents to a folder\n");
    printf("Choice: ");

    int choice = read_choice();

    char output_directory[MAX_PATH];

    if (select_directory(output_directory) != 0)
        return;

    int result;

    if (choice == 1)
    {
        char filename[MAX_PATH];
        char output_path[MAX_PATH];

        if (read_input("Enter output filename: ",
                       filename, sizeof(filename)) != 0)
            return;

        if (make_output_path(output_directory, filename,
                             output_path, sizeof(output_path)) != 0)
        {
            printf("Invalid filename.\n");
            return;
        }

        result = decompress_archive_to_file(
            archive_path, output_path);
    }
    else if (choice == 2)
    {
        char folder_name[MAX_PATH];
        char output_path[MAX_PATH];

        if (read_input("Enter output folder name: ",
                       folder_name, sizeof(folder_name)) != 0)
            return;

        if (make_output_path(output_directory, folder_name,
                             output_path, sizeof(output_path)) != 0)
        {
            printf("Invalid folder name.\n");
            return;
        }

        result = decompress_archive_to_directory(
            archive_path, output_path);
    }
    else
    {
        printf("Invalid choice.\n");
        return;
    }

    if (result == 0)
        printf("\nDecompression successful!\n");
    else
        printf("\nDecompression failed!\n");
}

int main(void)
{
    while (1)
    {
        printf("\n");
        printf("========================================\n");
        printf("     HYBRID LOSSLESS COMPRESSION TOOL\n");
        printf("========================================\n");
        printf("1. Compress File\n");
        printf("2. Decompress File\n");
        printf("3. Test Compressed File\n");
        printf("4. Performance Analysis\n");
        printf("5. Compression Statistics\n");
        printf("6. Exit\n");
        printf("----------------------------------------\n");
        printf("Enter your choice: ");

        switch (read_choice())
        {
            case 1:
                compress_menu();
                break;

            case 2:
                decompress_menu();
                break;

            case 3:
                printf("\nTest feature is not implemented yet.\n");
                break;

            case 4:
                printf("\nPerformance Analysis is not implemented yet.\n");
                break;

            case 5:
                printf("\nCompression Statistics is not implemented yet.\n");
                break;

            case 6:
                printf("\nThank you for using the compressor!\n");
                return 0;

            default:
                printf("\nInvalid choice. Try again.\n");
        }
    }
}