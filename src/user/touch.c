#include "types.h"
#include "fcntl.h"
#include "user.h"

int
main(int argc, char **argv)
{
  int status = 0;
  if (argc < 2) {
    fprintf(2, "usage: touch file...\n");
    return 1;
  }
  for (int arg = 1; arg < argc; arg++) {
    int fd = open(argv[arg], O_WRONLY | O_CREATE);
    if (fd < 0) {
      fprintf(2, "touch: cannot open %s\n", argv[arg]);
      status = 1;
    } else {
      close(fd);
    }
  }
  return status;
}
