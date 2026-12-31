#include "lib/types.h"
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define FTEXT (1)
#define FHCRC (1 << 1)
#define FEXTRA (1 << 2)
#define FNAME (1 << 3)
#define FCOMMENT (1 << 4)
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define DEFAULT_OS 255

#define MAXPATHLEN 255

bool reserved_bits_zero(char bit) {
  for (u8 i = 5; i < 7; i++) {
    if ((bit & (1 << i)) != 0)
      return false;
  }
  return true;
}

bool is_valid_size(unsigned char *buf, size_t size) {
  size_t calculated_size = (size_t)buf[0] + ((size_t)buf[1] << 8) +
                           ((size_t)buf[2] << 16) + ((size_t)buf[3] << 24);
  printf("size: %zu\ncalculated size: %zu\n", size, calculated_size);
  return calculated_size == size;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "Please provide a .gz file path.\n");
    return -1;
  }

  char path[MAXPATHLEN + 1] = {0};
  strcpy(path, argv[1]);

  struct stat fs;
  int success = stat(path, &fs);
  if (success == -1) {
    // fprintf(stdout, "Invalid file path.\n");
    perror("stat");
    return -1;
  }

  int fd = open(path, O_RDONLY);
  size_t cursor = 0;
  i8 ret = 0;
  size_t buf_size = fs.st_size, total_read = 0;
  unsigned char *buf = malloc(buf_size);
  ssize_t last_read = read(fd, buf, MIN(32 << 20, buf_size));
  if (last_read == -1) {
    ret = 1;
    fprintf(stderr, "Couldn't read file.\n");
    goto clean;
  }
  total_read += last_read;

  if (buf[0] != 0x1f || buf[1] != 0x8b) {
    fprintf(stderr, "Not a valid .gz file.\n");
    ret = 1;
    goto clean;
  }

  if (buf[2] != 8) {
    fprintf(stderr,
            "File compressed using something other than the deflate method.\n");
    ret = 1;
    goto clean;
  }

  printf("FLG: %02x\n", buf[3]);
  time_t mtime = (long)buf[4] + ((long)buf[5] << 8) + ((long)buf[6] << 16) +
                 ((long)buf[7] << 24);

  char last_modified_str[40] = {0};
  struct tm *tm_info = gmtime(&mtime);
  strftime(last_modified_str, 40, "%a, %d %b %Y %H:%M:%S GMT", tm_info);
  printf("MTIME: %02x %02x %02x %02x (%s)\n", buf[4], buf[5], buf[6], buf[7],
         last_modified_str);
  printf("XFL: %02x\n", buf[8]);
  if (buf[8] != 0x0 && buf[8] != 0x2 && buf[8] != 0x4) {
    fprintf(stderr, "XFL incorrect value.\n");
    ret = 1;
    goto clean;
  }
  printf("OS: %02x\n", buf[9]);

  printf("######################################\n");
  cursor += 10;
  if (buf[3] & FEXTRA) {
    // Extra fields are set
    printf("Extra fields are set.\n");
    unsigned int extra_len = buf[cursor] + (buf[cursor + 1] << 8);
    printf("XLEN: %02x %02x (%d)\n", buf[cursor], buf[cursor + 1], extra_len);
    cursor += 2 + extra_len;
  }
  if (buf[3] & FNAME) {
    // Name is present (zero-terminated)
    printf("Name: ");
    char c;
    int i = 0;
    while ((c = buf[cursor + i]) != 0) {
      putchar(c);
      i++;
    }
    putchar(10);
    cursor += i + 1;
  }
  if (buf[3] & FCOMMENT) {
    // Comment is present (zero-terminated)
    printf("Comment: ");
    char c;
    int i = 0;
    while ((c = buf[cursor + i]) != 0) {
      putchar(c);
      i++;
    }
    putchar(10);
    cursor += i + 1;
  }
  if (buf[3] & FHCRC) {
    printf("CRC16: %02x %02x\n", buf[cursor], buf[cursor + 1]);
    cursor += 2;
  }
  if (!reserved_bits_zero(buf[3])) {
    printf("reserved: %x\n", buf[3]);
    fprintf(stderr, "Reserved bits are set, exiting.\n");
    ret = 1;
    goto clean;
  }

  while (last_read > 0 && total_read < buf_size) {
    last_read =
        read(fd, buf + total_read, MIN(32 << 20, buf_size - total_read));
    if (last_read == -1) {
      ret = 1;
      fprintf(stderr, "Couldn't read from file.\n");
      goto clean;
    }
    total_read += last_read;
  }
  printf("header end: %zu\ndata size: %zu\n", cursor, buf_size - cursor - 8);
  if (buf_size <= cursor + 8) {
    fprintf(stderr, "File is truncated.\n");
    ret = 1;
    goto clean;
  }
  // Will be used later once the file is decompressed
  // if (!is_valid_size(buf + (size_t)(buf_size - 4), buf_size - cursor - 8)) {
  //   fprintf(stderr, "File is corrupted.\n");
  //   ret = 1;
  //   goto clean;
  // }

  printf("%zu######################################\n", cursor);
clean:
  free(buf);
  close(fd);
  return ret;
}
