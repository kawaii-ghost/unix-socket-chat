#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>
#include <threads.h>
#include <limits.h>

#define SOCKET_PATH "/tmp/unix_socket"

void reader(int sock)
{
        while (true) {
                char buf[255] = {0};
                size_t ret = read(sock, buf, sizeof(buf) - 1);
                if (ret == 0 || memcmp("exit", buf, 4) == 0) {
                        putchar('\n');
                        close(sock);
                        exit(EXIT_SUCCESS);
                }
                printf("\rserver : %s", buf);
                printf("client : ");
        }
}

void writer(int sock)
{
        setvbuf(stdout, NULL, _IONBF, BUFSIZ);
        while (true) {
                printf("client : ");
                char buf[255];
                size_t ret = read(STDIN_FILENO, buf, sizeof(buf));
                write(sock, buf, ret);
                if (memcmp("exit", buf, 4) == 0) {
                        close(sock);
                        exit(EXIT_SUCCESS);
                }
        }
}

int main(void)
{
        int sock = socket(AF_UNIX, SOCK_STREAM, 0);
        if (sock < 0) {
                perror("socket");
                return EXIT_FAILURE;
        }
        
        struct sockaddr_un addr = {.sun_family = AF_UNIX};
        strncpy(addr.sun_path, SOCKET_PATH, sizeof(SOCKET_PATH) - 1);

        puts("Connecting...");
        if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
                perror("connect");
                close(sock);
                return EXIT_FAILURE;
        }

        thrd_t read_socket, write_socket;
        thrd_create(&read_socket, (thrd_start_t)&reader, (void *)sock);
        thrd_detach(read_socket);
        thrd_create(&write_socket, (thrd_start_t)&writer, (void *)sock);
        thrd_detach(write_socket);
        sleep(UINT_MAX);
}
