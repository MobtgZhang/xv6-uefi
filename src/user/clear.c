#include "types.h"
#include "user.h"

int
main(void)
{
  const char clear[] = "\033[2J\033[H";
  exit(write(1, clear, sizeof(clear) - 1) != sizeof(clear) - 1);
}
