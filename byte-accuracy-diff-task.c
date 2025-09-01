#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

#define BUF_SIZE 4096

int copy_file(const char *src, const char *dst) {
    int src_fd = open(src, O_RDONLY);
    if (src_fd < 0) {
        perror("Error opening source file");
        return -1;
    }

    struct stat st;
    if (fstat(src_fd, &st) < 0) {
        perror("Error getting source file info");
        close(src_fd);
        return -1;
    }

    int dst_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, st.st_mode & 0777);
    if (dst_fd < 0) {
        perror("Error opening destination file");
        close(src_fd);
        return -1;
    }

    char buffer[BUF_SIZE];
    ssize_t bytes_read, bytes_written;

    while ((bytes_read = read(src_fd, buffer, BUF_SIZE)) > 0) {
        int all_zero = 1;
        for (ssize_t i = 0; i < bytes_read; i++) {
            if (buffer[i] != 0) {
                all_zero = 0;
                break;
            }
        }

        if (all_zero) {
            if (lseek(dst_fd, bytes_read, SEEK_CUR) == (off_t)-1) {
                perror("Error seeking in destination file");
                close(src_fd);
                close(dst_fd);
                return -1;
            }
        } else {
            ssize_t left = bytes_read;
            char *ptr = buffer;
            while (left > 0) {
                bytes_written = write(dst_fd, ptr, left);
                if (bytes_written < 0) {
                    if (errno == EINTR) continue;
                    perror("Error writing to destination file");
                    close(src_fd);
                    close(dst_fd);
                    return -1;
                }
                left -= bytes_written;
                ptr += bytes_written;
            }
        }
    }

    if (bytes_read < 0) {
        perror("Error reading from source file");
        close(src_fd);
        close(dst_fd);
        return -1;
    }

    close(src_fd);
    close(dst_fd);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <source_file> <destination_file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    printf("Copying file: %s -> %s\n", argv[1], argv[2]);

    if (copy_file(argv[1], argv[2]) == 0) {
        printf("File copied successfully\n");
    } else {
        printf("File copy failed\n");
        return EXIT_FAILURE;
    }

    printf("\nVerify byte accuracy using binary comparison:\n");
    printf("   fc /b %s %s\n", argv[1], argv[2]);
    printf("If the output is empty, the files are identical\n");

    return EXIT_SUCCESS;
}