#include "types.h"
#include "user.h"

int
main(int argc, char **argv)
{
  const char *name = argc > 0 ? argv[0] : "power";
  const char *slash;
  while ((slash = strchr(name, '/')) != 0)
    name = slash + 1;

  if (argc != 1) {
    fprintf(2, "usage: %s\n", name);
    exit(1);
  }

  if (!strcmp(name, "reboot"))
    powerctl(1);
  else if (!strcmp(name, "halt") || !strcmp(name, "shutdown"))
    powerctl(0);
  fprintf(2, "%s: power operation failed\n", name);
  exit(1);
}
