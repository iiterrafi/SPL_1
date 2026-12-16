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

    if (file_browser_select("/", BROWSER_FILE,
                            path, MAX_PATH) != 0)
    {
        printf("File selection cancelled.\n");
        return -1;
    }

    printf("\nSelected file: %s\n", path);
    return 0;
}

/* Get the filename or folder name from a full path. */
static const char *get_filename(const char *path)
{
    const char *slash = strrchr(path, '/');

    return slash ? slash + 1 : path;
}

/* Select a directory using the browser. */
static int select_directory(char *path, const char *message)
{
    printf("\n%s\n", message);
    printf("Press S to select the current directory.\n");

    if (file_browser_select("/", BROWSER_DIRECTORY,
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

    printf("\n========== ARCHIVE DESTINATION ==========\n");
    printf("Choose the directory where your .cmp archive will be saved.\n");

    if (select_directory(directory, "Select the destination directory for the .cmp archive.") != 0)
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

/* Automatically generate the archive filename. */
static int select_archive_destination_auto(
    const char *source_path,
    char *archive_path)
{
    char directory[MAX_PATH];
    char filename[MAX_PATH];

    printf("\n========== ARCHIVE DESTINATION ==========\n");

    if (select_directory(directory,
        "Choose where to save the automatically named .cmp archive.") != 0)
        return -1;

    int length = snprintf(filename, sizeof(filename),
                          "%s.cmp", get_filename(source_path));

    if (length < 0 || (size_t)length >= sizeof(filename))
        return -1;

    if (make_output_path(directory, filename,
                         archive_path, MAX_PATH) != 0)
        return -1;

    printf("\nArchive will be saved as: %s\n", archive_path);

    return 0;
}

static int generate_output_name(
    const char *archive_path,
    int is_file,
    char *output_name,
    size_t output_size);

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

    if (choice != 1 && choice != 2)
    {
        printf("Invalid choice.\n");
        return;
    }

    char output_directory[MAX_PATH];
    char output_name[MAX_PATH];
    char output_path[MAX_PATH];

    if (select_directory(
            output_directory,
            "Select where you want to extract the files.") != 0)
        return;

    if (generate_output_name(
            archive_path,
            choice == 1,
            output_name,
            sizeof(output_name)) != 0)
    {
        printf("Could not generate output name.\n");
        return;
    }

    if (make_output_path(
            output_directory,
            output_name,
            output_path,
            sizeof(output_path)) != 0)
    {
        printf("Invalid output path.\n");
        return;
    }

    printf("\nOutput will be created as:\n%s\n", output_path);

    int result;

    if (choice == 1)
    {
        result = decompress_archive_to_file(
            archive_path, output_path);
    }
    else
    {
        result = decompress_archive_to_directory(
            archive_path, output_path);
    }

    if (result == 0)
        printf("\nDecompression successful!\n");
    else
        printf("\nDecompression failed!\n");
}

static int generate_output_name(
    const char *archive_path,
    int is_file,
    char *output_name,
    size_t output_size)
{
    const char *filename = strrchr(archive_path, '/');

    filename = filename ? filename + 1 : archive_path;

    size_t length = strlen(filename);

    /* Remove the .cmp extension. */
    if (length < 4 || strcmp(filename + length - 4, ".cmp") != 0)
        return -1;

    length -= 4;

    if (is_file)
    {
        /* Insert _compressed before the original extension. */
        const char *extension = NULL;

        for (size_t i = length; i > 0; i--)
        {
            if (filename[i - 1] == '.')
            {
                extension = filename + i - 1;
                break;
            }
        }

        size_t base_length = extension
                                 ? (size_t)(extension - filename)
                                 : length;

        size_t extension_length = length - base_length;

        if (base_length + 11 + extension_length + 1 > output_size)
            return -1;

        memcpy(output_name, filename, base_length);
        memcpy(output_name + base_length, "_compressed", 11);
        memcpy(output_name + base_length + 11,
               filename + base_length, extension_length);

        output_name[base_length + 11 + extension_length] = '\0';
    }
    else
    {
        if (length + 12 > output_size)
            return -1;

        memcpy(output_name, filename, length);
        memcpy(output_name + length, "_compressed", 12);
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
            select_archive_destination_auto(input_path, archive_path) != 0)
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

        if (select_directory(directory,
            "Select the folder you want to compress.") != 0 ||
            select_archive_destination_auto(directory, archive_path) != 0)
            return;

        if (compress_directory_to_archive(
                directory, archive_path, level) == 0)
            printf("\nFolder compression successful!\n");
        else
            printf("\nFolder compression failed!\n");
    }
}

/* Test a compressed archive without extracting files. */
static void test_menu(void){
    printf("\n========== TEST COMPRESSED FILE ==========\n");

    char archive_path[MAX_PATH];

    if (select_file(archive_path) != 0)
        return;

    printf("\nTesting archive: %s\n", archive_path);

    if (test_archive(archive_path) == 0)
        printf("\nArchive integrity verified successfully!\n");
    else
        printf("\nArchive test failed. The archive may be corrupted.\n");
}

int main(){
    while (1){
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

        switch (read_choice()){
            case 1:
                compress_menu();
                break;

            case 2:
                decompress_menu();
                break;

            case 3:
                test_menu();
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