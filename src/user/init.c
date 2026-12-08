// init: The initial user-level program

#include "types.h"
#include "stat.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "user.h"
#include "fcntl.h"

char *argv[] = {"sh", 0};

int
main(void)
{
  int pid, wpid;

  if (open("/dev/console", O_RDWR) < 0) {
    if (mknod("/dev/console", CONSOLE, 0) < 0 ||
        open("/dev/console", O_RDWR) < 0)
      exit(1);
  }
  dup(0); // stdout
  dup(0); // stderr

  if (chdir("/root") < 0)
    exit(1);
  if (setenv("USER", "root") < 0 || setenv("HOME", "/root") < 0 ||
      setenv("HOSTNAME", "xv6") < 0 || setenv("PATH", "/bin:/sbin") < 0 ||
      setenv("PWD", "/root") < 0)
    exit(1);

  for (;;) {
    printf("init: starting sh\n");
    pid = fork();
    if (pid < 0) {
      printf("init: fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      exec("/bin/sh", argv);
      printf("init: exec sh failed\n");
      exit(1);
    }

    for (;;) {
      // this call to wait() returns if the shell exits,
      // or if a parentless process exits.
      wpid = wait((int *)0);
      if (wpid == pid) {
        // the shell exited; restart it.
        break;
      } else if (wpid < 0) {
        printf("init: wait returned an error\n");
        exit(1);
      } else {
        // it was a parentless process; do nothing.
      }
    }
  }
}
