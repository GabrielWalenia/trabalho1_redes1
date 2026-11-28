#include <stdio.h>
#include <sys/socket.h>

#include "rede.h"

int main()
{
    int sock_fd = cria_raw_socket("veth2");
    unsigned char buffer[2] = {"A\0"};
    ssize_t enviado = send(sock_fd, buffer, 2, 0);
    fechar_socket(sock_fd);
    return 0;
}
