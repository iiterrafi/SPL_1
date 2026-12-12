#define _XOPEN_SOURCE 700
#define COLUMNS 3
#define COLUMN_WIDTH 32

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>
#include "file_browser.h"

typedef struct {
    char name[NAME_MAX + 1];
    int is_directory;
} BrowserEntry;

#define MAX_ENTRIES 1000

static int compare_entries(const void *a, const void *b){
    const BrowserEntry *x = a;
    const BrowserEntry *y = b;

    if (x->is_directory != y->is_directory)
        return y->is_directory - x->is_directory;

    return strcasecmp(x->name, y->name);
}


int file_browser_select(
    const char *start_directory,
    BrowserMode mode,
    char *selected_path,
    size_t path_size) {
    if (!selected_path || path_size == 0)
        return -1;

    char current[PATH_MAX];

    if (!realpath(start_directory ? start_directory : ".", current))
    {
        perror("Cannot open starting directory");
        return -1;
    }

    while (1)
    {
        DIR *dir = opendir(current);

        if (!dir)
        {
            perror("Cannot open directory");
            return -1;
        }

        BrowserEntry *entries =
            malloc(MAX_ENTRIES * sizeof(BrowserEntry));

        if (!entries)
        {
            closedir(dir);
            return -1;
        }

        size_t count = 0;
        struct dirent *item;

        while ((item = readdir(dir)) != NULL)
        {
            if (strcmp(item->d_name, ".") == 0 ||
                strcmp(item->d_name, "..") == 0)
                continue;

            if (count >= MAX_ENTRIES)
                break;

            char full_path[PATH_MAX];

            int written;

            if (strcmp(current, "/") == 0)
                written = snprintf(full_path, sizeof(full_path),
                                   "/%s", item->d_name);
            else
                written = snprintf(full_path, sizeof(full_path),
                                   "%s/%s", current, item->d_name);
            if (written < 0 || written >= PATH_MAX)
                continue;

            struct stat st;

            if (lstat(full_path, &st) != 0 ||
                S_ISLNK(st.st_mode))
                continue;

            if (!S_ISDIR(st.st_mode) && !S_ISREG(st.st_mode))
                continue;

            /* In directory mode, hide individual files */
            if (mode == BROWSER_DIRECTORY && !S_ISDIR(st.st_mode))
                continue;
            snprintf(entries[count].name,
                     sizeof(entries[count].name),
                     "%s", item->d_name);

            entries[count].is_directory = S_ISDIR(st.st_mode);
            count++;
        }

        closedir(dir);

        qsort(entries, count, sizeof(BrowserEntry), compare_entries);

        printf("\n========================================\n");
        printf("             FILE BROWSER\n");
        printf("========================================\n");
        printf("Current Directory:\n%s\n\n", current);

        

        size_t rows = (count + COLUMNS - 1) / COLUMNS;

        for (size_t row = 0; row < rows; row++){
            for (size_t col = 0; col < COLUMNS; col++){
                size_t index = col * rows + row;

                if (index < count){
                    char label[NAME_MAX + 32];

                    snprintf(label, sizeof(label),
                             "%zu. %s %s",
                             index + 1,
                             entries[index].is_directory ? "[DIR]" : "[FILE]",
                             entries[index].name);

                    printf("%-*.*s", COLUMN_WIDTH, COLUMN_WIDTH, label);
                }
            }

            printf("\n");
        }

        printf("\n----------------------------------------\n");
        printf("0. Go to Parent Directory\n");

        if (mode == BROWSER_DIRECTORY)
            printf("S. Select This Directory\n");

        printf("Q. Cancel\n");
        printf("----------------------------------------\n");
        printf("Enter your choice: ");

        char input[32];

        if (!fgets(input, sizeof(input), stdin))
        {
            free(entries);
            return -1;
        }

        input[strcspn(input, "\n")] = '\0';

        if (strcasecmp(input, "q") == 0)
        {
            free(entries);
            return -1;
        }

        if (mode == BROWSER_DIRECTORY &&
            strcasecmp(input, "s") == 0)
        {
            if (strlen(current) >= path_size)
            {
                free(entries);
                return -1;
            }

            strcpy(selected_path, current);
            free(entries);
            return 0;
        }

        char *end;
        long choice = strtol(input, &end, 10);

        if (input[0] == '\0' || *end != '\0' ||
            choice < 0 || choice > (long)count)
        {
            printf("Invalid choice.\n");
            free(entries);
            continue;
        }

        if (choice == 0)
        {
            if (strcmp(current, "/") != 0)
            {
                char *slash = strrchr(current, '/');

                if (slash)
                {
                    if (slash == current)
                        slash[1] = '\0';
                    else
                        *slash = '\0';
                }
            }

            free(entries);
            continue;
        }

        BrowserEntry selected = entries[choice - 1];
        free(entries);

        char next_path[PATH_MAX];

        int written;

        if (strcmp(current, "/") == 0)
            written = snprintf(next_path, sizeof(next_path),
                               "/%s", selected.name);
        else
            written = snprintf(next_path, sizeof(next_path),
                               "%s/%s", current, selected.name);
        if (written < 0 || written >= PATH_MAX)
        {
            printf("Path is too long.\n");
            continue;
        }

        if (selected.is_directory)
        {
            if (mode == BROWSER_DIRECTORY)
            {
                strcpy(current, next_path);
            }
            else
            {
                strcpy(current, next_path);
            }

            continue;
        }

        if (mode == BROWSER_FILE)
        {
            if (strlen(next_path) >= path_size)
            {
                printf("Selected path is too long.\n");
                continue;
            }

            strcpy(selected_path, next_path);
            return 0;
        }

        printf("Please select a directory.\n");
    }
}
