// Shell.

#include "types.h"
#include "user.h"
#include "fcntl.h"
#include "param.h"

// Parsed command representation
#define EXEC  1
#define REDIR 2
#define PIPE  3
#define LIST  4
#define BACK  5
#define GROUP 6

#define MAXARGS MAXARG
#define LINE_SIZE 128

struct cmd {
  int type;
};

struct execcmd {
  int type;
  char *argv[MAXARGS];
  char *eargv[MAXARGS];
};

struct redircmd {
  int type;
  struct cmd *cmd;
  char *file;
  char *efile;
  int mode;
  int fd;
};

struct pipecmd {
  int type;
  struct cmd *left;
  struct cmd *right;
};

struct listcmd {
  int type;
  struct cmd *left;
  struct cmd *right;
};

struct backcmd {
  int type;
  struct cmd *cmd;
};

int fork1(void); // Fork but panics on failure.
void panic(char *) __attribute__((noreturn));
struct cmd *parsecmd(char *);
void runcmd(struct cmd *) __attribute__((noreturn));
int gettoken(char **, char *, char **, char **);

static char cwd[MAXPATH];
static void *nodes[2 * LINE_SIZE];
static int node_count;
static const char *syntax_error;

static int
stateful(const char *name)
{
  return name && (!strcmp(name, "cd") || !strcmp(name, "export") ||
                  !strcmp(name, "unset") || !strcmp(name, "exit"));
}

static int
namechar(char ch)
{
  return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
         (ch >= '0' && ch <= '9') || ch == '_';
}

static int
expand(const char *word, char *out)
{
  char name[MAXPATH];
  char quote = 0;
  uint len = 0;
  while (*word) {
    if (*word == quote) {
      quote = 0;
      word++;
    } else if (!quote && (*word == '\'' || *word == '"')) {
      quote = *word++;
    } else if (*word == '$' && quote != '\'' && (namechar(word[1]) || word[1] == '{')) {
      int braces = *++word == '{';
      word += braces;
      const char *start = word;
      while (namechar(*word))
        word++;
      uint size = word - start;
      if (!size || size >= sizeof(name) || (braces && *word != '}'))
        return -1;
      memmove(name, start, size);
      name[size] = 0;
      word += braces;
      const char *value = getenv(name);
      if (value) {
        size = strlen(value);
        if (size >= MAXPATH - len)
          return -1;
        memmove(out + len, value, size);
        len += size;
      }
    } else {
      if (len == MAXPATH - 1)
        return -1;
      if (*word == '\\' && quote != '\'')
        word++;
      out[len++] = *word++;
    }
  }
  out[len] = 0;
  return 0;
}

static int
changecwd(const char *path)
{
  char next[MAXPATH];
  if (!path || !*path)
    return -1;
  strcpy(next, *path == '/' ? "/" : cwd);
  uint len = strlen(next);
  for (const char *part = path; *part;) {
    if (*part == '/') {
      part++;
      continue;
    }
    const char *end = strchr(part, '/');
    uint size = end ? end - part : strlen(part);
    if (size == 2 && part[0] == '.' && part[1] == '.') {
      while (len > 1 && next[--len] != '/')
        ;
      if (len == 0)
        len = 1;
    } else if (size != 1 || *part != '.') {
      if (len + (len > 1) + size >= sizeof(next))
        return -1;
      if (len > 1)
        next[len++] = '/';
      memmove(next + len, part, size);
      len += size;
    }
    part += size;
  }
  next[len] = 0;
  if (chdir(path) < 0)
    return -1;
  strcpy(cwd, next);
  return setenv("PWD", cwd);
}

static int
builtin(char **argv)
{
  const char *name = argv[0];
  if (!strcmp(name, "help")) {
    printf("Built-ins: help, cd [dir], pwd, export NAME=value, unset NAME, exit\n");
    printf("Commands: cat clear echo env grep halt kill ln ls mkdir reboot rm rmdir sh shutdown sync touch wc\n");
    printf("Operators: | < > >> ; &   Variables: $NAME or ${NAME}\n");
    printf("Quotes: 'literal', \"with $expansion\", or \\ to escape one character\n");
    return 0;
  }
  if (!strcmp(name, "pwd")) {
    printf("%s\n", cwd);
    return 0;
  }
  if (!stateful(name))
    return -1;
  if (!strcmp(name, "cd")) {
    if ((!argv[1] || !argv[2]) && changecwd(argv[1] ? argv[1] : getenv("HOME")) == 0)
      return 0;
    fprintf(2, "cd: cannot change directory\n");
    return 1;
  }
  if (!strcmp(name, "exit")) {
    if (!argv[1] || !argv[2])
      exit(argv[1] ? atoi(argv[1]) : 0);
    fprintf(2, "usage: exit [status]\n");
    return 1;
  }
  if (!argv[1] || argv[2]) {
    fprintf(2, "usage: %s %s\n", name, !strcmp(name, "export") ? "NAME=value" : "NAME");
    return 1;
  }
  char *equal = strchr(argv[1], '=');
  if (!strcmp(name, "export") && equal) {
    *equal = 0;
    if (setenv(argv[1], equal + 1) == 0)
      return 0;
  } else if (!strcmp(name, "unset") && unsetenv(argv[1]) == 0) {
    return 0;
  }
  fprintf(2, "%s: invalid variable or environment is full\n", name);
  return 1;
}

static int
runexec(char **argv, int builtins_only)
{
  char *expanded[MAXARGS] = {0};
  char *words = malloc(MAXARGS * MAXPATH);
  if (!words)
    panic("out of memory");
  int status = 1;
  for (int arg = 0; argv[arg]; arg++) {
    expanded[arg] = words + arg * MAXPATH;
    if (expand(argv[arg], expanded[arg]) < 0) {
      fprintf(2, "sh: invalid or oversized expansion\n");
      goto done;
    }
  }
  if (builtins_only && !stateful(expanded[0])) {
    status = -1;
    goto done;
  }
  status = builtin(expanded);
  if (status < 0) {
    execvp(expanded[0], expanded);
    fprintf(2, "sh: %s: command not found or cannot execute\n", expanded[0]);
    status = 127;
  }
done:
  free(words);
  return status;
}

static void
runlist(struct cmd *cmd)
{
  while (cmd && cmd->type == LIST) {
    struct listcmd *list = (struct listcmd *)cmd;
    runlist(list->left);
    cmd = list->right;
  }
  if (!cmd)
    return;
  if (cmd->type == EXEC) {
    char **argv = ((struct execcmd *)cmd)->argv;
    if (!argv[0] || runexec(argv, 1) >= 0)
      return;
  }
  if (fork1() == 0)
    runcmd(cmd);
  wait(0);
}

// Execute cmd.  Never returns.
void
runcmd(struct cmd *cmd)
{
  int p[2];
  struct backcmd *bcmd;
  struct execcmd *ecmd;
  struct pipecmd *pcmd;
  struct redircmd *rcmd;
  char path[MAXPATH];

  if (cmd == 0)
    exit(1);

  switch (cmd->type) {
  default:
    panic("runcmd");

  case EXEC:
    ecmd = (struct execcmd *)cmd;
    if (ecmd->argv[0] == 0)
      exit(1);
    exit(runexec(ecmd->argv, 0));

  case REDIR:
    rcmd = (struct redircmd *)cmd;
    close(rcmd->fd);
    if (expand(rcmd->file, path) < 0 || open(path, rcmd->mode) < 0) {
      fprintf(2, "open %s failed\n", rcmd->file);
      exit(1);
    }
    runcmd(rcmd->cmd);
    break;

  case LIST:
    runlist(cmd);
    break;

  case GROUP:
    runlist(((struct backcmd *)cmd)->cmd);
    break;

  case PIPE:
    pcmd = (struct pipecmd *)cmd;
    if (pipe(p) < 0)
      panic("pipe");
    if (fork1() == 0) {
      close(1);
      dup(p[1]);
      close(p[0]);
      close(p[1]);
      runcmd(pcmd->left);
    }
    if (fork1() == 0) {
      close(0);
      dup(p[0]);
      close(p[0]);
      close(p[1]);
      runcmd(pcmd->right);
    }
    close(p[0]);
    close(p[1]);
    wait(0);
    wait(0);
    break;

  case BACK:
    bcmd = (struct backcmd *)cmd;
    if (fork1() == 0)
      runcmd(bcmd->cmd);
    break;
  }
  exit(0);
}

int
getcmd(char *buf, int nbuf)
{
  const char *user = getenv("USER"), *host = getenv("HOSTNAME"), *home = getenv("HOME");
  const char *where = cwd;
  const char *prefix = "";
  if (home && *home) {
    uint len = strlen(home);
    while (len > 1 && home[len - 1] == '/')
      len--;
    if (strlen(cwd) >= len && memcmp(home, cwd, len) == 0 &&
        (cwd[len] == '/' || cwd[len] == 0 || len == 1)) {
      where = cwd + len;
      if (len == 1 && *where)
        where = cwd;
      prefix = "~";
    }
  }
  fprintf(2, "%s@%s:%s%s$ ", user ? user : "root", host ? host : "xv6", prefix, where);
  memset(buf, 0, nbuf);
  gets(buf, nbuf);
  if (buf[0] == 0) // EOF
    return -1;
  return 0;
}

int
main(void)
{
  static char buf[LINE_SIZE];
  int fd;
  const char *pwd = getenv("PWD");
  strcpy(cwd, pwd && *pwd == '/' && strlen(pwd) < sizeof(cwd) ? pwd : "/");

  // Ensure that three file descriptors are open.
  while ((fd = open("/dev/console", O_RDWR)) >= 0) {
    if (fd >= 3) {
      close(fd);
      break;
    }
  }

  // Read and run input commands.
  while (getcmd(buf, sizeof(buf)) >= 0) {
    char *cmd = buf;
    while (*cmd == ' ' || *cmd == '\t')
      cmd++;
    if (*cmd == '\n') // is a blank command
      continue;
    runlist(parsecmd(cmd));
    while (node_count)
      free(nodes[--node_count]);
  }
  exit(0);
}

void
panic(char *s)
{
  fprintf(2, "%s\n", s);
  exit(1);
}

int
fork1(void)
{
  int pid;

  pid = fork();
  if (pid == -1)
    panic("fork");
  return pid;
}

//PAGEBREAK!
// Constructors

static void *
allocnode(uint size)
{
  if (node_count == sizeof(nodes) / sizeof(nodes[0]))
    panic("too many command nodes");
  void *node = malloc(size);
  if (!node)
    panic("out of memory");
  nodes[node_count++] = node;
  return memset(node, 0, size);
}

struct cmd *
execcmd(void)
{
  struct execcmd *cmd;

  cmd = allocnode(sizeof(*cmd));
  cmd->type = EXEC;
  return (struct cmd *)cmd;
}

struct cmd *
redircmd(struct cmd *subcmd, char *file, char *efile, int mode, int fd)
{
  struct redircmd *cmd;

  cmd = allocnode(sizeof(*cmd));
  cmd->type = REDIR;
  cmd->cmd = subcmd;
  cmd->file = file;
  cmd->efile = efile;
  cmd->mode = mode;
  cmd->fd = fd;
  return (struct cmd *)cmd;
}

struct cmd *
pipecmd(struct cmd *left, struct cmd *right)
{
  struct pipecmd *cmd;

  cmd = allocnode(sizeof(*cmd));
  cmd->type = PIPE;
  cmd->left = left;
  cmd->right = right;
  return (struct cmd *)cmd;
}

struct cmd *
listcmd(struct cmd *left, struct cmd *right)
{
  struct listcmd *cmd;

  cmd = allocnode(sizeof(*cmd));
  cmd->type = LIST;
  cmd->left = left;
  cmd->right = right;
  return (struct cmd *)cmd;
}

struct cmd *
subcmd(int type, struct cmd *child)
{
  struct backcmd *cmd;

  cmd = allocnode(sizeof(*cmd));
  cmd->type = type;
  cmd->cmd = child;
  return (struct cmd *)cmd;
}
//PAGEBREAK!
// Parsing

char whitespace[] = " \t\r\n\v";
char symbols[] = "<|>&;()";

int
gettoken(char **ps, char *es, char **q, char **eq)
{
  char *s;
  int ret;

  s = *ps;
  while (s < es && strchr(whitespace, *s))
    s++;
  if (q)
    *q = s;
  ret = *s;
  switch (*s) {
  case 0:
    break;
  case '|':
  case '(':
  case ')':
  case ';':
  case '&':
  case '<':
    s++;
    break;
  case '>':
    s++;
    if (*s == '>') {
      ret = '+';
      s++;
    }
    break;
  default:
    ret = 'a';
    char quote = 0;
    while (s < es && *s != '\r' && *s != '\n') {
      if (!quote && (strchr(whitespace, *s) || strchr(symbols, *s)))
        break;
      if (*s == quote)
        quote = 0;
      else if (!quote && (*s == '\'' || *s == '"'))
        quote = *s;
      else if (*s == '\\' && quote != '\'') {
        s++;
        if (s == es || *s == '\r' || *s == '\n') {
          ret = -1;
          break;
        }
      }
      s++;
    }
    if (quote)
      ret = -1;
    break;
  }
  if (eq)
    *eq = s;

  while (s < es && strchr(whitespace, *s))
    s++;
  *ps = s;
  return ret;
}

int
peek(char **ps, char *es, char *toks)
{
  char *s;

  s = *ps;
  while (s < es && strchr(whitespace, *s))
    s++;
  *ps = s;
  return *s && strchr(toks, *s);
}

struct cmd *parseline(char **, char *);
struct cmd *parsepipe(char **, char *);
struct cmd *parseexec(char **, char *);
struct cmd *nulterminate(struct cmd *);

static struct cmd *
invalid(const char *message)
{
  syntax_error = message;
  return 0;
}

struct cmd *
parsecmd(char *s)
{
  char *es;
  struct cmd *cmd;

  es = s + strlen(s);
  syntax_error = 0;
  cmd = parseline(&s, es);
  peek(&s, es, "");
  if (syntax_error || s != es) {
    fprintf(2, "sh: %s\n", syntax_error ? syntax_error : "syntax error");
    return 0;
  }
  nulterminate(cmd);
  return cmd;
}

struct cmd *
parseline(char **ps, char *es)
{
  struct cmd *cmd;

  cmd = parsepipe(ps, es);
  while (cmd && peek(ps, es, "&")) {
    gettoken(ps, es, 0, 0);
    cmd = subcmd(BACK, cmd);
  }
  if (cmd && peek(ps, es, ";")) {
    gettoken(ps, es, 0, 0);
    cmd = listcmd(cmd, parseline(ps, es));
  }
  return cmd;
}

struct cmd *
parsepipe(char **ps, char *es)
{
  struct cmd *cmd;

  cmd = parseexec(ps, es);
  if (cmd && peek(ps, es, "|")) {
    gettoken(ps, es, 0, 0);
    cmd = pipecmd(cmd, parsepipe(ps, es));
  }
  return cmd;
}

struct cmd *
parseredirs(struct cmd *cmd, char **ps, char *es)
{
  int tok;
  char *q, *eq;

  while (cmd && peek(ps, es, "<>")) {
    tok = gettoken(ps, es, 0, 0);
    int word = gettoken(ps, es, &q, &eq);
    if (word < 0)
      return invalid("unterminated quote or escape");
    if (word != 'a')
      return invalid("missing file for redirection");
    switch (tok) {
    case '<':
      cmd = redircmd(cmd, q, eq, O_RDONLY, 0);
      break;
    case '>':
      cmd = redircmd(cmd, q, eq, O_WRONLY | O_CREATE | O_TRUNC, 1);
      break;
    case '+': // >>
      cmd = redircmd(cmd, q, eq, O_WRONLY | O_CREATE | O_APPEND, 1);
      break;
    }
  }
  return cmd;
}

struct cmd *
parseblock(char **ps, char *es)
{
  struct cmd *cmd;

  gettoken(ps, es, 0, 0);
  cmd = parseline(ps, es);
  if (syntax_error)
    return 0;
  if (!peek(ps, es, ")"))
    return invalid("missing )");
  gettoken(ps, es, 0, 0);
  return parseredirs(subcmd(GROUP, cmd), ps, es);
}

struct cmd *
parseexec(char **ps, char *es)
{
  char *q, *eq;
  int tok, argc;
  struct execcmd *cmd;
  struct cmd *ret;

  if (peek(ps, es, "("))
    return parseblock(ps, es);

  ret = execcmd();
  cmd = (struct execcmd *)ret;

  argc = 0;
  ret = parseredirs(ret, ps, es);
  while (ret && !peek(ps, es, "|)&;")) {
    if ((tok = gettoken(ps, es, &q, &eq)) == 0)
      break;
    if (tok < 0)
      return invalid("unterminated quote or escape");
    if (tok != 'a')
      return invalid("syntax error");
    if (argc == MAXARGS - 1)
      return invalid("too many arguments");
    cmd->argv[argc] = q;
    cmd->eargv[argc] = eq;
    argc++;
    ret = parseredirs(ret, ps, es);
  }
  cmd->argv[argc] = 0;
  cmd->eargv[argc] = 0;
  return ret;
}

// NUL-terminate all the counted strings.
struct cmd *
nulterminate(struct cmd *cmd)
{
  int i;
  struct backcmd *bcmd;
  struct execcmd *ecmd;
  struct listcmd *lcmd;
  struct pipecmd *pcmd;
  struct redircmd *rcmd;

  if (cmd == 0)
    return 0;

  switch (cmd->type) {
  case EXEC:
    ecmd = (struct execcmd *)cmd;
    for (i = 0; ecmd->argv[i]; i++)
      *ecmd->eargv[i] = 0;
    break;

  case REDIR:
    rcmd = (struct redircmd *)cmd;
    nulterminate(rcmd->cmd);
    *rcmd->efile = 0;
    break;

  case PIPE:
    pcmd = (struct pipecmd *)cmd;
    nulterminate(pcmd->left);
    nulterminate(pcmd->right);
    break;

  case LIST:
    lcmd = (struct listcmd *)cmd;
    nulterminate(lcmd->left);
    nulterminate(lcmd->right);
    break;

  case BACK:
  case GROUP:
    bcmd = (struct backcmd *)cmd;
    nulterminate(bcmd->cmd);
    break;
  }
  return cmd;
}
