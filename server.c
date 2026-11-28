#include <stdio.h>
#include <sys/socket.h>
#include "rede.h"
int main()
{

    int sock_fd = cria_raw_socket("veth1");
    unsigned char buffer[2];
    int bytes_lidos;
    // printf("Executou!\n");
    do
    {
        bytes_lidos = recv(sock_fd, buffer, 2, 0);
    } while (bytes_lidos <= 0);

    printf("%s\n", buffer);

    fechar_socket(sock_fd);
    return 0;
}