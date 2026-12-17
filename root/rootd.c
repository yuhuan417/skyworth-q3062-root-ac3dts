#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>

#define ROOTD_SOCK "/dev/socket/rootd"

static void daemonize(void) {
    pid_t pid = fork();
    if (pid < 0) exit(1);
    if (pid > 0) exit(0);
    setsid();
    pid = fork();
    if (pid < 0) exit(1);
    if (pid > 0) exit(0);
    umask(022);
    chdir("/");
    int fd = open("/dev/null", O_RDWR);
    if (fd >= 0) { dup2(fd, 0); dup2(fd, 1); dup2(fd, 2); if (fd > 2) close(fd); }
}

static int read_all(int fd, void *buf, size_t len) {
    char *p = buf;
    while (len > 0) {
        ssize_t n = read(fd, p, len);
        if (n == 0) return -1;
        if (n < 0) { if (errno == EINTR) continue; return -1; }
        p += n; len -= (size_t)n;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--daemon") == 0) daemonize();
    signal(SIGCHLD, SIG_IGN);
    signal(SIGPIPE, SIG_IGN);
    unlink(ROOTD_SOCK);
    int lfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (lfd < 0) return 1;
    struct sockaddr_un sa;
    memset(&sa, 0, sizeof(sa));
    sa.sun_family = AF_UNIX;
    strncpy(sa.sun_path, ROOTD_SOCK, sizeof(sa.sun_path) - 1);
    umask(077);
    if (bind(lfd, (struct sockaddr *)&sa, sizeof(sa)) < 0) return 1;
    chmod(ROOTD_SOCK, 0600);
    if (listen(lfd, 8) < 0) return 1;
    for (;;) {
        int cfd = accept(lfd, NULL, NULL);
        if (cfd < 0) { if (errno == EINTR) continue; break; }
        pid_t pid = fork();
        if (pid == 0) {
            close(lfd);
            uint32_t len = 0;
            if (read_all(cfd, &len, 4) < 0) _exit(1);
            len = ntohl(len);
            if (len == 0 || len > (1024 * 1024)) _exit(1);
            char *cmd = malloc(len + 1);
            if (!cmd) _exit(1);
            if (read_all(cfd, cmd, len) < 0) _exit(1);
            cmd[len] = 0;
            dup2(cfd, 0); dup2(cfd, 1); dup2(cfd, 2);
            if (cfd > 2) close(cfd);
            setenv("PATH", "/sbin:/system/sbin:/system/bin:/system/xbin", 1);
            execl("/system/bin/sh", "sh", "-c", cmd, NULL);
            _exit(127);
        }
        close(cfd);
    }
    return 0;
}
