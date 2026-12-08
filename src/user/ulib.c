#include "types.h"
#include "stat.h"
#include "fcntl.h"
#include "cpu.h"
#include "vm.h"
#include "user.h"
#include "param.h"

char **environ;

//
// wrapper so that it's OK if main() does not call exit().
//
void
start(int argc, char **argv)
{
  int r;
  extern int main(int argc, char **argv);
  environ = argv + argc + 1;
  r = main(argc, argv);
  exit(r);
}

int
exec(const char *path, char **argv)
{
  return sys_exec(path, argv, environ);
}

int
execvp(const char *name, char **argv)
{
  if (strchr(name, '/'))
    return exec(name, argv);
  const char *part = getenv("PATH");
  uint len = strlen(name);
  while (part) {
    const char *end = strchr(part, ':');
    uint prefix = end ? end - part : strlen(part);
    char path[MAXPATH];
    if (prefix + 1 + len < sizeof(path)) {
      if (prefix) {
        memmove(path, part, prefix);
        path[prefix] = '/';
      }
      strcpy(path + prefix + (prefix != 0), name);
      exec(path, argv);
    }
    part = end ? end + 1 : 0;
  }
  return -1;
}

static char *owned[MAXENV - 1];
static char *entries[MAXENV];

static int
envindex(const char *name)
{
  uint len = strlen(name);
  int index;
  for (index = 0; environ[index]; index++) {
    char *equal = strchr(environ[index], '=');
    if (equal && equal - environ[index] == len &&
        memcmp(environ[index], name, len) == 0)
      break;
  }
  return index;
}

char *
getenv(const char *name)
{
  char *entry = environ[envindex(name)];
  return entry ? strchr(entry, '=') + 1 : 0;
}

int
setenv(const char *name, const char *value)
{
  if (!*name || strchr(name, '='))
    return -1;
  int index = envindex(name);
  if (index >= MAXENV - 1)
    return -1;
  uint len = strlen(name);
  char *entry = malloc(len + strlen(value) + 2);
  if (!entry)
    return -1;
  memmove(entry, name, len);
  entry[len] = '=';
  strcpy(entry + len + 1, value);
  if (environ != entries) {
    for (int slot = 0; environ[slot]; slot++)
      entries[slot] = environ[slot];
    environ = entries;
  }
  if (owned[index])
    free(owned[index]);
  owned[index] = entries[index] = entry;
  return 0;
}

int
unsetenv(const char *name)
{
  if (!*name || strchr(name, '='))
    return -1;
  int index = envindex(name);
  if (!environ[index])
    return 0;
  if (owned[index])
    free(owned[index]);
  for (; environ[index]; index++) {
    environ[index] = environ[index + 1];
    owned[index] = index < MAXENV - 2 ? owned[index + 1] : 0;
  }
  return 0;
}

char *
strcpy(char *s, const char *t)
{
  char *os;

  os = s;
  while ((*s++ = *t++) != 0)
    ;
  return os;
}

int
strcmp(const char *p, const char *q)
{
  while (*p && *p == *q)
    p++, q++;
  return (uchar)*p - (uchar)*q;
}

uint
strlen(const char *s)
{
  int n;

  for (n = 0; s[n]; n++)
    ;
  return n;
}

void *
memset(void *dst, int c, uint n)
{
  char *cdst = (char *)dst;
  int i;
  for (i = 0; i < n; i++) {
    cdst[i] = c;
  }
  return dst;
}

char *
strchr(const char *s, char c)
{
  for (; *s; s++)
    if (*s == c)
      return (char *)s;
  return 0;
}

char *
gets(char *buf, int max)
{
  int i, cc;
  char c;

  for (i = 0; i + 1 < max;) {
    cc = read(0, &c, 1);
    if (cc < 1)
      break;
    buf[i++] = c;
    if (c == '\n' || c == '\r')
      break;
  }
  buf[i] = '\0';
  return buf;
}

int
stat(const char *n, struct stat *st)
{
  int fd;
  int r;

  fd = open(n, O_RDONLY);
  if (fd < 0)
    return -1;
  r = fstat(fd, st);
  close(fd);
  return r;
}

int
atoi(const char *s)
{
  int n;

  n = 0;
  while ('0' <= *s && *s <= '9')
    n = n * 10 + *s++ - '0';
  return n;
}

void *
memmove(void *vdst, const void *vsrc, int n)
{
  char *dst;
  const char *src;

  dst = vdst;
  src = vsrc;
  if (src > dst) {
    while (n-- > 0)
      *dst++ = *src++;
  } else {
    dst += n;
    src += n;
    while (n-- > 0)
      *--dst = *--src;
  }
  return vdst;
}

int
memcmp(const void *s1, const void *s2, uint n)
{
  const char *p1 = s1, *p2 = s2;
  while (n-- > 0) {
    if (*p1 != *p2) {
      return *p1 - *p2;
    }
    p1++;
    p2++;
  }
  return 0;
}

void *
memcpy(void *dst, const void *src, uint n)
{
  return memmove(dst, src, n);
}

char *
sbrk(int n)
{
  return sys_sbrk(n, SBRK_EAGER);
}

char *
sbrklazy(int n)
{
  return sys_sbrk(n, SBRK_LAZY);
}
