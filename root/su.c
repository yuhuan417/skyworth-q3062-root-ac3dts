#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define ROOTD_SOCK "/dev/socket/rootd"

static void direct_exec(int argc, char **argv, const char *cmd) {
    if (setgid(0) != 0 || setuid(0) != 0) { perror("su"); exit(1); }
    if (cmd) {
        execl("/system/bin/sh", "sh", "-c", cmd, NULL);
    } else if (argc > 1) {
        execvp(argv[1], argv + 1);
    } else {
        execl("/system/bin/sh", "sh", NULL);
    }
    perror("su");
    exit(127);
}

static int write_all(int fd, const void *buf, size_t len) {
    const char *p = buf;
    while (len > 0) {
        ssize_t n = write(fd, p, len);
        if (n < 0) { if (errno == EINTR) continue; return -1; }
        p += n; len -= (size_t)n;
    }
    return 0;
}

int main(int argc, char **argv) {
    char *cmdbuf = NULL;
    const char *cmd = NULL;
    int sock = -1;
    struct sockaddr_un sa;

    if (argc >= 3 && strcmp(argv[1], "-c") == 0) {
        cmd = argv[2];
    } else if (argc > 1) {
        size_t total = 1;
        for (int i = 1; i < argc; i++) total += strlen(argv[i]) + 1;
        cmdbuf = malloc(total);
        if (!cmdbuf) return 1;
        cmdbuf[0] = 0;
        for (int i = 1; i < argc; i++) {
            if (i > 1) strcat(cmdbuf, " ");
            strcat(cmdbuf, argv[i]);
        }
        cmd = cmdbuf;
    }

    sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock >= 0) {
        memset(&sa, 0, sizeof(sa));
        sa.sun_family = AF_UNIX;
        strncpy(sa.sun_path, ROOTD_SOCK, sizeof(sa.sun_path) - 1);
        if (connect(sock, (struct sockaddr *)&sa, sizeof(sa)) == 0) {
            const char *sendcmd = cmd ? cmd : "exec /system/bin/sh";
            uint32_t len = htonl((uint32_t)strlen(sendcmd));
            if (write_all(sock, &len, 4) == 0 && write_all(sock, sendcmd, strlen(sendcmd)) == 0) {
                signal(SIGPIPE, SIG_IGN);
                int stdin_open = 1;
                char buf[8192];
                for (;;) {
                    struct pollfd pfd[2];
                    int nfds = 0;
                    pfd[nfds].fd = sock; pfd[nfds].events = POLLIN; nfds++;
                    if (stdin_open) { pfd[nfds].fd = 0; pfd[nfds].events = POLLIN; nfds++; }
                    int pr = poll(pfd, nfds, -1);
                    if (pr < 0) { if (errno == EINTR) continue; break; }
                    if (pfd[0].revents & (POLLIN | POLLHUP | POLLERR)) {
                        ssize_t n = read(sock, buf, sizeof(buf));
                        if (n <= 0) break;
                        if (write_all(1, buf, (size_t)n) != 0) break;
                    }
                    if (stdin_open && (pfd[1].revents & (POLLIN | POLLHUP | POLLERR))) {
                        ssize_t n = read(0, buf, sizeof(buf));
                        if (n <= 0) { shutdown(sock, SHUT_WR); stdin_open = 0; }
                        else if (write_all(sock, buf, (size_t)n) != 0) { stdin_open = 0; }
                    }
                }
                close(sock);
                return 0;
            }
        }
        close(sock);
    }
    direct_exec(argc, argv, cmd);
    return 127;
}
