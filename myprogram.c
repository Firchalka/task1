#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define DEFAULT_BLOCK_SIZE 4096

static void die(const char *msg)
{
    perror(msg);
    exit(EXIT_FAILURE);
}

static void usage(const char *prog)
{
    fprintf(stderr, "Usage: %s [-b block_size] [input_file] output_file\n", prog);
    exit(EXIT_FAILURE);
}

static void write_all(int fd, const unsigned char *buf, size_t count)
{
    size_t done = 0;

    while (done < count) {
        ssize_t w = write(fd, buf + done, count - done);
        if (w < 0) {
            if (errno == EINTR) {
                continue;
            }
            die("write");
        }
        done += (size_t)w;
    }
}

int main(int argc, char *argv[])
{
    int block_size = DEFAULT_BLOCK_SIZE;
    int opt;

    while ((opt = getopt(argc, argv, "b:")) != -1) {
        switch (opt) {
            case 'b': {
                char *end = NULL;
                long value = strtol(optarg, &end, 10);
                if (*optarg == '\0' || *end != '\0' || value <= 0 || value > INT_MAX) {
                    fprintf(stderr, "Error: invalid block size\n");
                    return EXIT_FAILURE;
                }
                block_size = (int)value;
                break;
            }
            default:
                usage(argv[0]);
        }
    }

    int remaining = argc - optind;
    if (remaining != 1 && remaining != 2) {
        usage(argv[0]);
    }

    int in_fd = STDIN_FILENO;
    int out_fd = -1;

    if (remaining == 1) {
        out_fd = open(argv[optind], O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (out_fd < 0) {
            die("open output");
        }
    } else {
        in_fd = open(argv[optind], O_RDONLY);
        if (in_fd < 0) {
            die("open input");
        }

        out_fd = open(argv[optind + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (out_fd < 0) {
            int saved = errno;
            close(in_fd);
            errno = saved;
            die("open output");
        }
    }

    unsigned char *buf = malloc((size_t)block_size);
    if (!buf) {
        fprintf(stderr, "Error: malloc failed\n");
        if (in_fd != STDIN_FILENO) {
            close(in_fd);
        }
        close(out_fd);
        return EXIT_FAILURE;
    }

    off_t total_size = 0;

    for (;;) {
        ssize_t n = read(in_fd, buf, (size_t)block_size);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            free(buf);
            die("read");
        }
        if (n == 0) {
            break;
        }

        total_size += (off_t)n;

        bool all_zero = true;
        for (ssize_t i = 0; i < n; i++) {
            if (buf[i] != 0) {
                all_zero = false;
                break;
            }
        }

        if (all_zero) {
            if (lseek(out_fd, n, SEEK_CUR) == (off_t)-1) {
                free(buf);
                die("lseek");
            }
        } else {
            write_all(out_fd, buf, (size_t)n);
        }
    }

    if (ftruncate(out_fd, total_size) < 0) {
        free(buf);
        die("ftruncate");
    }

    free(buf);

    if (in_fd != STDIN_FILENO) {
        close(in_fd);
    }
    close(out_fd);

    return EXIT_SUCCESS;
}
