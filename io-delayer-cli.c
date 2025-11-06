#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

#define SYSFS_PATH "/sys/kernel/io_delayer/delay_us"

void print_usage(const char *prog_name) {
    printf("Usage: %s [get|set <delay_us>]\n", prog_name);
    printf("\nCommands:\n");
    printf("  get                 Get current delay value in microseconds\n");
    printf("  set <delay_us>      Set delay value in microseconds (0 = no delay)\n");
    printf("\nExamples:\n");
    printf("  %s get              # Show current delay\n", prog_name);
    printf("  %s set 1000         # Set 1ms delay for each IO operation\n", prog_name);
    printf("  %s set 0            # Disable delays\n", prog_name);
}

int get_delay(void) {
    int fd;
    char buffer[32];
    ssize_t bytes_read;

    fd = open(SYSFS_PATH, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "Error opening %s: %s\n", SYSFS_PATH, strerror(errno));
        fprintf(stderr, "Make sure the io_delayer kernel module is loaded.\n");
        return -1;
    }

    bytes_read = read(fd, buffer, sizeof(buffer) - 1);
    close(fd);

    if (bytes_read < 0) {
        fprintf(stderr, "Error reading delay value: %s\n", strerror(errno));
        return -1;
    }

    buffer[bytes_read] = '\0';
    printf("Current IO delay: %s microseconds\n", buffer);

    return 0;
}

int set_delay(unsigned long delay_us) {
    int fd;
    char buffer[32];
    ssize_t bytes_written;

    fd = open(SYSFS_PATH, O_WRONLY);
    if (fd < 0) {
        fprintf(stderr, "Error opening %s: %s\n", SYSFS_PATH, strerror(errno));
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
    } else {
        fprintf(stderr, "Error: Unknown command '%s'\n", argv[1]);
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
