#include "types.h"
#include "user.h"

int
main(int argc, char **argv)
{
  if (argc == 1) {
    for (char **entry = environ; *entry; entry++)
      printf("%s\n", *entry);
    return 0;
  }
  execvp(argv[1], argv + 1);
  fprintf(2, "env: cannot execute %s\n", argv[1]);
  return 1;
}
