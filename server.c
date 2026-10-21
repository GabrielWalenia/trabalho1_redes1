#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <net/ethernet.h>
#include <linux/if_packet.h>
#include <net/if.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "rede.h"
#define NOME "nome_interface"

void error(const char *msg)
{
    perror(msg);
    exit(1);
}

int main(int argc, char *argv[])
{
    int ifindex = if_nametoindex(NOME);
    struct sockaddr_ll endereco = {0};
    endereco.sll_family = AF_PACKET;
    endereco.sll_protocol = htons(ETH_P_ALL);
    endereco.sll_ifindex = ifindex;
    socklen_t *length_ptr;
    unsigned char *buffer;
    int sockfd = cria_raw_socket(NOME);
    // prepara o soquete para receber conexões
    if (listen(sockfd, 10) < 0)
        return -1;
    accept(sockfd,(struct sockaddr *) &endereco, length_ptr);
    recv(sockfd, buffer, sizeof(buffer), 0);
    // Falha critica de segurança -> mudar
    printf("%s", buffer);
    return 0;
}