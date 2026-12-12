#ifndef FILE_BROWSER_H
#define FILE_BROWSER_H

#include <stddef.h>

typedef enum
{
    BROWSER_FILE,
    BROWSER_DIRECTORY
} BrowserMode;

int file_browser_select(
    const char *start_directory,
    BrowserMode mode,
    char *selected_path,
    size_t path_size
);

#endif
