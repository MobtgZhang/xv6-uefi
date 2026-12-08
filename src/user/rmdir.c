#include "types.h"
#include "stat.h"
#include "user.h"

int
main(int argc, char **argv)
{
  if (argc < 2) {
    fprintf(2, "usage: rmdir directory...\n");
    return 1;
  }
  int status = 0;
  for (int arg = 1; arg < argc; arg++) {
    struct stat info;
    if (stat(argv[arg], &info) < 0 || info.type != T_DIR || unlink(argv[arg]) < 0) {
      fprintf(2, "rmdir: cannot remove %s\n", argv[arg]);
      status = 1;
    }
  }
  return status;
}
