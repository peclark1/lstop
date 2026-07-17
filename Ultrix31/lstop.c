#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
main(argc, argv)
int argc;
char *argv[];
{
    int s, ns, len, n;
    struct sockaddr_in sin, from;
    char buf[32];

    int port;

    signal(SIGPIPE, SIG_IGN);

    if (argc != 2) {
        printf("Usage: %s <port>\n", argv[0]);
        exit(1);
    }

    port = atoi(argv[1]);
    if (port <= 0) {
        printf("Invalid port: %s\n", argv[1]);
        exit(1);
    }

    if ((s = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket");
        exit(1);
    }

    sin.sin_family = AF_INET;
    sin.sin_port = htons(port);
    sin.sin_addr.s_addr = INADDR_ANY;

    if (bind(s, &sin, sizeof(sin)) < 0) {
        perror("bind");
        exit(1);
    }

    printf("\r\nStarting automated shutdown listener on port %d.\r\n", port);

    listen(s, 5);

    for (;;) {
        len = sizeof(from);
        if ((ns = accept(s, &from, &len)) < 0) {
            perror("accept");
            continue;
        }

        n = read(ns, buf, sizeof(buf) - 1);
        if (n <= 0) {
            if (n < 0)
                perror("read");
            shutdown(ns, 1); close(ns);
            continue;
        }

        buf[n] = '\0';

        while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r')) {
            buf[n-1] = '\0';
            n--;
        }

        if (strcmp(buf, "SHUTDOWN") == 0) {
            printf("Valid shutdown command received. Invoking script...\n");
            shutdown(ns, 1); close(ns);
            close(s);

            execl("/bin/sh", "sh", "/sd", (char *)0);

            perror("execl");
            exit(1);

        } else if (strcmp(buf, "QUIT") == 0) {

            printf("Quit command received. Exiting.\n");
            shutdown(ns, 1); close(ns);
            close(s);
            exit(0);

        } else if (strcmp(buf, "STATUS") == 0) {        
            write(ns, "OK\n", 3);
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "DATE") == 0) {        
            send_command_output(ns, "/bin/date");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "WHO") == 0) {
            send_command_output(ns, "/bin/who");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "UPTIME") == 0) {
            send_command_output(ns, "/usr/ucb/uptime");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "DF") == 0) {
            send_command_output(ns, "/bin/df");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "PS") == 0) {
            send_command_output(ns, "/bin/ps");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "MOUNT") == 0) {
            send_command_output(ns, "/etc/mount");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "NETSTATA") == 0) {
            send_command_output(ns, "/user2/lstop/netstata.sh");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "NETSTATI") == 0) {
            send_command_output(ns, "/user2/lstop/netstati.sh");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "NETSTATM") == 0) {
            send_command_output(ns, "/user2/lstop/netstatm.sh");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "NETSTATRN") == 0) {
            send_command_output(ns, "/user2/lstop/netstatrn.sh");
            shutdown(ns, 1); close(ns);
        } else if (strcmp(buf, "NETSTATS") == 0) {
            send_command_output(ns, "/user2/lstop/netstats.sh");
            shutdown(ns, 1); close(ns);
        }
        else if (strcmp(buf, "HELP") == 0) {write(ns, "Commands:\n", 10);
            write(ns, "STATUS   - basic health check\n", 31);
            write(ns, "DATE     - system date/time\n", 28);
            write(ns, "UPTIME   - system uptime\n", 27);
            write(ns, "WHO      - logged in users\n", 27);
            write(ns, "DF       - disk usage\n", 22);
            write(ns, "PS       - list running processes\n", 34);
            write(ns, "MOUNT    - show mounted filesystems\n", 36);
            write(ns, "NETSTAT  - show network information\n", 36);
            write(ns, "SHUTDOWN - shutdown system\n", 28);
            write(ns, "QUIT     - stop listener\n", 27); 
            shutdown(ns, 1); close(ns);
        }
        else 
        {
            printf("Ignoring invalid command: '%s'\n", buf);
            write(ns, "ERROR: unknown command\n", 23);
            shutdown(ns, 1); close(ns);
        }
    }
}

send_command_output(ns, cmd)
int ns;
char *cmd;
{
    FILE *fp;
    char line[512];
    int len;

    printf("send_command_output: starting %s\n", cmd);

    fp = popen(cmd, "r");
    if (fp == NULL) {
        write(ns, "ERROR: popen failed\n", 20);
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        len = strlen(line);
        if (write_all(ns, line, len) < 0) {
            perror("write");
            break;
        }
    }
    printf("send_command_output: before pclose %s\n", cmd);
    pclose(fp);
    printf("send_command_output: after pclose %s\n", cmd);
}

write_all(fd, buf, len)
int fd;
char *buf;
int len;
{
    int n;
    int done = 0;

    printf("In write_all, len=%d\n", len);
    while (done < len) {
        n = write(fd, buf + done, len - done);
        if (n <= 0)
            return -1;
        done += n;
    }
    return 0;
}
