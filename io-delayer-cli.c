#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

#define SYSFS_BASE "/sys/kernel/io_delayer"
#define SYSFS_DELAY SYSFS_BASE "/delay_us"
#define SYSFS_BLK_DELAY SYSFS_BASE "/blk_delay_us"
#define SYSFS_BLK_HOOK SYSFS_BASE "/blk_hook_symbol"

void print_usage(const char *prog_name) {
    printf("Usage: %s <command> [args]\n", prog_name);
    printf("\nCommands:\n");
    printf("  get                      Get VFS delay_us\n");
    printf("  set <delay_us>           Set VFS delay_us (0 disables)\n");
    printf("  get-blk                  Get block-layer blk_delay_us\n");
    printf("  set-blk <delay_us>       Set block-layer blk_delay_us (0 disables)\n");
    printf("  status                   Show VFS delay, blk delay, and blk hook symbol\n");
    printf("\nExamples:\n");
    printf("  %s get                   # Show current VFS delay\n", prog_name);
    printf("  %s set 1000              # Set 1ms VFS delay per op\n", prog_name);
    printf("  %s get-blk               # Show current block-layer delay\n", prog_name);
    printf("  %s set-blk 5000          # Set 5ms block-layer delay\n", prog_name);
    printf("  %s status                # Show combined status\n", prog_name);
}

static int read_sysfs_ulong(const char *path, unsigned long *out) {
    int fd;
    char buffer[32];
    ssize_t bytes_read;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        return -1;
    }

    bytes_read = read(fd, buffer, sizeof(buffer) - 1);
    close(fd);

    if (bytes_read < 0) {
        return -1;
    }

    buffer[bytes_read] = '\0';
    if (out) {
        *out = strtoul(buffer, NULL, 10);
    }
    return 0;
}

static int read_sysfs_string(const char *path, char *buf, size_t buflen) {
    int fd;
    ssize_t bytes_read;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        return -1;
    }

    bytes_read = read(fd, buf, buflen - 1);
    close(fd);

    if (bytes_read < 0) {
        return -1;
    }

    buf[bytes_read] = '\0';
    // Trim trailing newlines
    for (ssize_t i = bytes_read - 1; i >= 0; i--) {
        if (buf[i] == '\n' || buf[i] == '\r') buf[i] = '\0'; else break;
    }
    return 0;
}

int get_delay(void) {
    unsigned long val;
    if (read_sysfs_ulong(SYSFS_DELAY, &val) < 0) {
        fprintf(stderr, "Error opening %s: %s\n", SYSFS_DELAY, strerror(errno));
        fprintf(stderr, "Make sure the io_delayer kernel module is loaded.\n");
        return -1;
    }
    printf("Current VFS delay: %lu microseconds\n", val);

    return 0;
}

int set_delay(unsigned long delay_us) {
    int fd;
    char buffer[32];
    ssize_t bytes_written;

    fd = open(SYSFS_DELAY, O_WRONLY);
    if (fd < 0) {
        fprintf(stderr, "Error opening %s: %s\n", SYSFS_DELAY, strerror(errno));
        fprintf(stderr, "Make sure the io_delayer kernel module is loaded.\n");
        return -1;
    }

    snprintf(buffer, sizeof(buffer), "%lu", delay_us);
    bytes_written = write(fd, buffer, strlen(buffer));
    close(fd);

    if (bytes_written < 0) {
        fprintf(stderr, "Error setting delay value: %s\n", strerror(errno));
        return -1;
    }

    printf("IO delay set to %lu microseconds\n", delay_us);
    return 0;
}

int get_blk_delay(void) {
    unsigned long val;
    if (read_sysfs_ulong(SYSFS_BLK_DELAY, &val) < 0) {
        fprintf(stderr, "Error opening %s: %s\n", SYSFS_BLK_DELAY, strerror(errno));
        fprintf(stderr, "Make sure the io_delayer kernel module is loaded.\n");
        return -1;
    }
    printf("Current block delay: %lu microseconds\n", val);
    return 0;
}

int set_blk_delay(unsigned long delay_us) {
    int fd;
    char buffer[32];
    ssize_t bytes_written;

    fd = open(SYSFS_BLK_DELAY, O_WRONLY);
    if (fd < 0) {
        fprintf(stderr, "Error opening %s: %s\n", SYSFS_BLK_DELAY, strerror(errno));
        fprintf(stderr, "Make sure the io_delayer kernel module is loaded.\n");
        return -1;
    }

    snprintf(buffer, sizeof(buffer), "%lu", delay_us);
    bytes_written = write(fd, buffer, strlen(buffer));
    close(fd);

    if (bytes_written < 0) {
        fprintf(stderr, "Error setting block delay value: %s\n", strerror(errno));
        return -1;
    }

    printf("Block-layer delay set to %lu microseconds\n", delay_us);
    return 0;
}

int show_status(void) {
    unsigned long vfs_delay = 0, blk_delay = 0;
    char hook[128] = {0};

    if (read_sysfs_ulong(SYSFS_DELAY, &vfs_delay) < 0) {
        fprintf(stderr, "Error reading %s: %s\n", SYSFS_DELAY, strerror(errno));
        return -1;
    }
    if (read_sysfs_ulong(SYSFS_BLK_DELAY, &blk_delay) < 0) {
        fprintf(stderr, "Error reading %s: %s\n", SYSFS_BLK_DELAY, strerror(errno));
        return -1;
    }
    if (read_sysfs_string(SYSFS_BLK_HOOK, hook, sizeof(hook)) < 0) {
        strcpy(hook, "unknown");
    }

    printf("Status:\n");
    printf("  VFS delay_us:       %lu\n", vfs_delay);
    printf("  Block blk_delay_us: %lu\n", blk_delay);
    printf("  Block hook symbol:  %s\n", hook);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    if (strcmp(argv[1], "get") == 0) {
        return get_delay() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    } else if (strcmp(argv[1], "set") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: 'set' command requires a delay value\n");
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }

        char *endptr;
        unsigned long delay_us = strtoul(argv[2], &endptr, 10);

        if (*endptr != '\0') {
            fprintf(stderr, "Error: Invalid delay value '%s'\n", argv[2]);
            return EXIT_FAILURE;
        }

        return set_delay(delay_us) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    } else if (strcmp(argv[1], "get-blk") == 0) {
        return get_blk_delay() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    } else if (strcmp(argv[1], "set-blk") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Error: 'set-blk' command requires a delay value\n");
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }

        char *endptr;
        unsigned long delay_us = strtoul(argv[2], &endptr, 10);
        if (*endptr != '\0') {
            fprintf(stderr, "Error: Invalid delay value '%s'\n", argv[2]);
            return EXIT_FAILURE;
        }
        return set_blk_delay(delay_us) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    } else if (strcmp(argv[1], "status") == 0) {
        return show_status() == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    } else {
        fprintf(stderr, "Error: Unknown command '%s'\n", argv[1]);
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
