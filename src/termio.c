#include <dirent.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include "seal.h"

static struct termios orig;
static int raw_on;
static char *on_restore;
static int saved_stderr = -1;
static FILE *errlog;
static volatile sig_atomic_t resized;

static void hold_stderr(void)
{
    if (!isatty(STDERR_FILENO) || !(errlog = tmpfile()))
        return;
    fflush(stderr);
    saved_stderr = dup(STDERR_FILENO);
    dup2(fileno(errlog), STDERR_FILENO);
}

static void release_stderr(void)
{
    char buf[4096];
    size_t n;

    if (saved_stderr == -1)
        return;
    fflush(stderr);
    dup2(saved_stderr, STDERR_FILENO);
    close(saved_stderr);
    saved_stderr = -1;
    rewind(errlog);
    while ((n = fread(buf, 1, sizeof(buf), errlog)) > 0)
        fwrite(buf, 1, n, stderr);
    fclose(errlog);
}

static void restore(void)
{
    if (!raw_on)
        return;
    if (on_restore)
        fputs(on_restore, stdout);
    fflush(stdout);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig);
    release_stderr();
    raw_on = 0;
}

static void on_signal(int sig)
{
    restore();
    signal(sig, SIG_DFL);
    raise(sig);
}

static void on_winch(int sig)
{
    (void)sig;
    resized = 1;
}

static void catch_signals(void)
{
    struct sigaction sa = { .sa_handler = on_winch };
    int sigs[] = { SIGTERM, SIGHUP, SIGQUIT, SIGSEGV, SIGABRT, SIGBUS, SIGFPE };
    size_t i;

    for (i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++)
        signal(sigs[i], on_signal);
    sigaction(SIGWINCH, &sa, NULL);
}

static void termio_raw(seal_state *S)
{
    static int registered;
    struct termios raw;

    seal_checkargcmax(S, 1);
    if (raw_on) {
        seal_pushnull(S);
        return;
    }
    if (tcgetattr(STDIN_FILENO, &orig) == -1) {
        seal_throw(S, "stdin is not a terminal");
        return;
    }
    free(on_restore);
    on_restore = seal_gettop(S) == 1 ? strdup(seal_checkstring(S, 0)) : NULL;

    raw = orig;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~OPOST;
    raw.c_cflag |= CS8;
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);

    if (!registered) {
        setvbuf(stdout, NULL, _IOFBF, 1 << 16);
        atexit(restore);
        catch_signals();
        registered = 1;
    }
    hold_stderr();
    raw_on = 1;
    seal_pushnull(S);
}

static void termio_restore(seal_state *S)
{
    seal_checkargc(S, 0);
    restore();
    seal_pushnull(S);
}

static void termio_read(seal_state *S)
{
    struct pollfd p = { STDIN_FILENO, POLLIN, 0 };
    unsigned char c;
    int timeout = -1;
    int n;

    seal_checkargcmax(S, 1);
    if (seal_gettop(S) == 1)
        timeout = seal_checkint(S, 0);
    fflush(stdout);
    n = resized ? 0 : poll(&p, 1, timeout);
    if (resized) {
        resized = 0;
        seal_pushint(S, -2);
        return;
    }
    if (n <= 0 || read(STDIN_FILENO, &c, 1) != 1) {
        seal_pushint(S, -1);
        return;
    }
    seal_pushint(S, c);
}

static void termio_write(seal_state *S)
{
    seal_checkargc(S, 1);
    fputs(seal_checkstring(S, 0), stdout);
    seal_pushnull(S);
}

static void termio_flush(seal_state *S)
{
    seal_checkargc(S, 0);
    fflush(stdout);
    seal_pushnull(S);
}

static void termio_size(seal_state *S)
{
    struct winsize ws;

    seal_checkargc(S, 0);
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0) {
        ws.ws_col = 80;
        ws.ws_row = 24;
    }
    seal_newmap(S);
    seal_pushint(S, ws.ws_col);
    seal_setfield(S, -2, "w");
    seal_pushint(S, ws.ws_row);
    seal_setfield(S, -2, "h");
}

static void termio_char(seal_state *S)
{
    char c;

    seal_checkargc(S, 1);
    c = seal_checkint(S, 0);
    seal_pushlstring(S, &c, 1);
}

static void termio_dir(seal_state *S)
{
    DIR *d;
    struct dirent *e;
    char *out = NULL;
    size_t len = 0, cap = 0, n;

    seal_checkargc(S, 1);
    if (!(d = opendir(seal_checkstring(S, 0)))) {
        seal_pushnull(S);
        return;
    }
    while ((e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, ".."))
            continue;
        n = strlen(e->d_name);
        if (len + n + 2 > cap) {
            cap = (len + n + 2) * 2;
            out = realloc(out, cap);
        }
        if (len)
            out[len++] = '/';
        memcpy(out + len, e->d_name, n);
        len += n;
    }
    closedir(d);
    seal_pushlstring(S, out ? out : "", len);
    free(out);
}

static void termio_text(seal_state *S)
{
    char buf[4096];
    size_t i, n;
    FILE *f;

    seal_checkargc(S, 1);
    if (!(f = fopen(seal_checkstring(S, 0), "r"))) {
        seal_pushnull(S);
        return;
    }
    n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    for (i = 0; i < n; i++)
        if (buf[i] == '\0')
            buf[i] = ' ';
    while (n > 0 && buf[n - 1] == ' ')
        n--;
    seal_pushlstring(S, buf, n);
}

static void termio_stat(seal_state *S)
{
    struct stat st, to;
    char buf[96], kind = 'f';
    const char *path;
    int link;

    seal_checkargc(S, 1);
    path = seal_checkstring(S, 0);
    if (lstat(path, &st) != 0) {
        seal_pushnull(S);
        return;
    }
    link = S_ISLNK(st.st_mode);
    if (link && stat(path, &to) == 0)
        st = to;
    if (S_ISDIR(st.st_mode))
        kind = 'd';
    else if (!S_ISREG(st.st_mode))
        kind = 'o';
    snprintf(buf, sizeof(buf), "%c%s %lld %lld %o", kind, link ? "@" : "",
             (long long)st.st_size, (long long)st.st_mtime, (unsigned)(st.st_mode & 07777));
    seal_pushstring(S, buf);
}

static void termio_kill(seal_state *S)
{
    seal_checkargc(S, 2);
    seal_pushbool(S, kill(seal_checkint(S, 0), seal_checkint(S, 1)) == 0);
}

static const seal_reg termiolib[] = {
    { "raw",     termio_raw },
    { "restore", termio_restore },
    { "read",    termio_read },
    { "write",   termio_write },
    { "flush",   termio_flush },
    { "size",    termio_size },
    { "char",    termio_char },
    { "dir",     termio_dir },
    { "text",    termio_text },
    { "stat",    termio_stat },
    { "kill",    termio_kill },
    { NULL, NULL }
};

void sealopen_termio(seal_state *S)
{
    seal_newlib(S, termiolib);
    seal_setglobal(S, "TermIO");
}
