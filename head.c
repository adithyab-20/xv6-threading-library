#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

// Default lines to print if user doesn't specify
#define DEFAULT_N 10
#define INITIAL_LINE_CAPACITY 128

// Return 1 if all chars in s are digits, 0 otherwise
int alldigits(char *s) {
  for (int i = 0; s[i]; i++) {
    if (s[i] < '0' || s[i] > '9') return 0;
  }
  return 1;
}

// Parse arguments for head
// Supports: head, head FILE, head -n N FILE..., head -N FILE..., head < input
void parse_args(int argc, char *argv[], int *nlines, char ***files, int *numfiles) {
    *nlines = DEFAULT_N;
    *numfiles = 0;
    int i = 1;

    // Case: no arguments -> read from stdin, default nlines
    if (argc == 1) {
        *files = 0; // no files, means use stdin
        return;
    }

    // Case: "-n N ..." form
    if (strcmp(argv[1], "-n") == 0) {
        if (argc <= 2) {
            printf(2, "Error: -n requires a number.\n");
            exit();
        }
        *nlines = atoi(argv[2]);
        if (*nlines < 0) {
            printf(2, "Error: invalid line count '%s'.\n", argv[2]);
            exit();
        }
        i = 3; // files start after "-n N"
    }
    // Case: "-NUMBER" shorthand (e.g. -12)
    else if (argv[1][0] == '-' && alldigits(argv[1]+1)) {
        *nlines = atoi(argv[1] + 1); // skip '-'
        if (*nlines < 0) {
            printf(2, "Error: invalid line count '%s'.\n", argv[1]);
            exit();
        }
        i = 2; // files start after "-NUMBER"
    }
    // Case: unknown option (e.g. "-", "-x", "--")
    else if (argv[1][0] == '-') {
        if (argv[1][1] == '\0') {
            printf(2, "Error: '-' alone is not a valid option.\n");
        } else {
            printf(2, "Error: unknown option '%s'\n", argv[1]);
        }
        exit();
    }

    // Collect remaining arguments as filenames
    if (i < argc) {
        *files = &argv[i];
        *numfiles = argc - i;
    } else {
        *files = 0; // no filenames, means use stdin
    }
}

// Helper function to free all allocated lines
void free_lines(char **lines, int count) {
    if (!lines) return;
    for (int i = 0; i < count; i++) {
        if (lines[i]) {
            free(lines[i]);
        }
    }
    free(lines);
}

// Helper function to copy string data
void copy_string(char *dest, char *src, int len) {
    for (int i = 0; i < len; i++) {
        dest[i] = src[i];
    }
}

void head_fd(int fd, int nlines) {
    // Edge case: nlines is 0
    if (nlines <= 0) {
        return;
    }

    // Allocate array to hold pointers to lines
    char **lines = malloc(nlines * sizeof(char*));
    if (!lines) {
        printf(2, "head: malloc failed for lines array\n");
        return;
    }
    
    // Initialize all pointers to NULL for safe cleanup
    for (int i = 0; i < nlines; i++) {
        lines[i] = 0;
    }
    
    int lines_read = 0;
    char c;
    int line_capacity = INITIAL_LINE_CAPACITY;
    int line_pos = 0;
    
    // Allocate first line
    lines[0] = malloc(line_capacity);
    if (!lines[0]) {
        printf(2, "head: malloc failed for first line\n");
        free(lines);
        return;
    }
    
    // Read character by character
    int read_result;
    while (lines_read < nlines && (read_result = read(fd, &c, 1)) == 1) {
        // Check if we need to expand current line buffer
        if (line_pos >= line_capacity - 1) {  // -1 for null terminator
            int new_capacity = line_capacity * 2;
            char *new_line = malloc(new_capacity);
            if (!new_line) {
                printf(2, "head: malloc failed for line expansion\n");
                free_lines(lines, lines_read + 1);
                return;
            }
            
            // Copy old content to new buffer
            copy_string(new_line, lines[lines_read], line_pos);
            
            // Free old buffer and update pointer
            free(lines[lines_read]);
            lines[lines_read] = new_line;
            line_capacity = new_capacity;
        }
        
        // Add character to current line
        lines[lines_read][line_pos++] = c;
        
        // If newline, finalize current line and move to next
        if (c == '\n') {
            lines[lines_read][line_pos] = '\0';  // Null terminate
            lines_read++;
            
            // Reset for next line
            line_pos = 0;
            line_capacity = INITIAL_LINE_CAPACITY;
            
            // Allocate next line if we haven't reached nlines yet
            if (lines_read < nlines) {
                lines[lines_read] = malloc(line_capacity);
                if (!lines[lines_read]) {
                    printf(2, "head: malloc failed for line %d\n", lines_read);
                    free_lines(lines, lines_read);
                    return;
                }
            }
        }
    }
    
    // Handle last line if it doesn't end with newline
    if (line_pos > 0 && lines_read < nlines) {
        lines[lines_read][line_pos] = '\0';
        lines_read++;
    }
    
    // Edge case: read error (not EOF)
    if (read_result < 0) {
        printf(2, "head: read error\n");
        free_lines(lines, lines_read);
        return;
    }
    
    // Now print all the lines we collected
    for (int i = 0; i < lines_read; i++) {
        if (lines[i]) {
            // Use write instead of printf for exact output
            int len = 0;
            while (lines[i][len]) len++;
            write(1, lines[i], len);
        }
    }
    
    // Clean up all allocated memory
    free_lines(lines, lines_read);
}

// Head a file by name
void head_file(char *filename, int nlines) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        printf(2, "head: cannot open %s\n", filename);
        return;
    }
    head_fd(fd, nlines);
    close(fd);
}

// Head from stdin
void head_stdin(int nlines) {
    head_fd(0, nlines); // 0 = stdin
}

int main(int argc, char *argv[]) {
    int nlines, numfiles;
    char **files;

    parse_args(argc, argv, &nlines, &files, &numfiles);
    
    if (numfiles == 0) {
        // No file given -> read from stdin
        head_stdin(nlines);
    } else {
        for (int i = 0; i < numfiles; i++) {
            if (numfiles > 1) {
                printf(1, "==> %s <==\n", files[i]);
            }
            head_file(files[i], nlines);
        }
    }

    exit();
}