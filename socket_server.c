#include <limits.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <threads.h>

#define SOCKET_PATH "/tmp/unix_socket"

int server;

void reader(int sock)
{
        while (true) {
                char buf[255] = {0};
                size_t ret = read(sock, buf, sizeof(buf) - 1);
                if (ret == 0 || memcmp("exit", buf, 4) == 0) {
                        putchar('\n');
                        close(sock);
                        close(server);
                        unlink(SOCKET_PATH);
                        exit(EXIT_SUCCESS);
                }
                printf("\rclient : %s", buf);
                printf("server : ");
        }
}

void writer(int sock)
{
        setvbuf(stdout, NULL, _IONBF, BUFSIZ);
        while (true) {
                printf("server : ");
                char buf[255];
                size_t ret = read(STDIN_FILENO, buf, sizeof(buf));
                write(sock, buf, ret);
                if (memcmp("exit", buf, 4) == 0) {
                        close(sock);
                        close(server);
                        unlink(SOCKET_PATH);
                        exit(EXIT_SUCCESS);
                }
        }
}

int main(void)
{
        puts("Creating unix stream socket.");
        server = socket(AF_UNIX, SOCK_STREAM, 0);
        if (server < 0) {
                perror("socket");
                return EXIT_FAILURE;
        }
        
        unlink(SOCKET_PATH);

        struct sockaddr_un addr = {.sun_family = AF_UNIX};
        strncpy(addr.sun_path, SOCKET_PATH, sizeof(SOCKET_PATH) - 1);

        puts("Binding...");
        if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
                close(server);
                return EXIT_FAILURE;
        }

        puts("Listening...");
        if (listen(server, 10) < 0) {
                perror("listen");
                close(server);
                return EXIT_FAILURE;
        }

        int sock = accept(server, NULL, NULL);
        if (sock < 0) {
                perror("accept");
                close(server);
                return EXIT_FAILURE;
        }

        thrd_t read_socket, write_socket;
        thrd_create(&read_socket, (thrd_start_t)&reader, (void *)sock);
        thrd_detach(read_socket);
        thrd_create(&write_socket, (thrd_start_t)&writer, (void *)sock);
        thrd_detach(write_socket);

        sleep(UINT_MAX);
}
