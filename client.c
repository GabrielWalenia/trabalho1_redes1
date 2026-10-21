#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>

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
// void error(const char *msg)
// {
//     perror(msg);
//     exit(0);
// }

int main(int argc, char *argv[])
{
    // int sockfd, portno, n;
    // struct sockaddr_in serv_addr;
    // struct hostent *server;

    // char buffer[256];
    // if (argc < 3)
    // {
    //     fprintf(stderr, "Usage %s hostname port\n", argv[0]);
    //     exit(0);
    // }
    // portno = atoi(argv[2]);
    // sockfd = socket(AF_INET, SOCK_STREAM, 0);
    // if (sockfd < 0)
    // {
    //     error("ERROR opening socket");
    // }
    // server = gethostbyname(argv[1]);
    // if (server == NULL)
    // {
    //     fprintf(stderr, "ERROR, no such host");
    //     exit(0);
    // }

    // bzero((char *)&serv_addr, sizeof(serv_addr));
    // serv_addr.sin_family = AF_INET;
    // bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
    // serv_addr.sin_port = htons(portno);
    // if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr) < 0))
    //     error("ERROR conecting");
    // printf("Client: ");
    // while (1)
    // {
    //     bzero(buffer, 256);
    //     fgets(buffer, 255, stdin);
    //     n = write(sockfd, buffer, strlen(buffer));
    //     if (n < 0)
    //         error("Error writing to socket");
    //     bzero(buffer, 255);
    //     n = read(sockfd, buffer, 255);
    //     if (n < 0)
    //         error("Error reading from socket");
    //     printf("Server: %s\n", buffer);
    //     int i = strncmp("Bye", buffer, 3);
    //     if (i == 0)
    //         break;
    // }
    // close(sockfd);
    // return 0;

    /*
    Formato da mensagem:
        Preambulo: 7 bytes
        Marcador inicio: 3 bytes (1 byte?)
        Endereço destino: 6 bytes
        Endereço origem : 6 bytes
        Tamanho: 2 bytes
        Sequencial: 4 bytes
        tipo: 4 bytes
        Dados: 45 a 117 bytes
        CRC: 4 bytes 
    
    */

    int ifindex = if_nametoindex(NOME);
    struct sockaddr_ll endereco = {0};
    endereco.sll_family = AF_PACKET;
    endereco.sll_protocol = htons(ETH_P_ALL);
    endereco.sll_ifindex = ifindex;

    socklen_t length;
    unsigned char buffer[20] = "Oi, tudo bem?";
    int sockfd = cria_raw_socket(NOME);

    if(connect(sockfd, (struct sockaddr *) &endereco, sizeof(endereco)) < 0){
        fprintf(stderr, "Erro ao criar a conexão");
        return -1;
    }
    
    send(sockfd, buffer, sizeof(buffer), 0);
    return 0;
}
