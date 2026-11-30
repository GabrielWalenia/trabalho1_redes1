#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <net/ethernet.h>
#include <linux/if_packet.h>
#include <net/if.h>
#include <stdlib.h>
#include <sys/time.h>
#include <stdint.h>
#include <netinet/ip.h>
#include <unistd.h>
#include <string.h>

#include "rede.h"
#include "pacote.h"

#define ETHSIZE 14
#define IPHSIZE 20
#define TCPHSIZE 20

typedef unsigned char BYTE;    // 8 bits
typedef unsigned short BYTEx2; // 16 bits
typedef unsigned long BYTEx4;

long long timestamp()
{
    struct timeval tp;
    gettimeofday(&tp, NULL);
    return tp.tv_sec * 1000 + tp.tv_usec / 1000;
}

int protocolo_e_valido(char *buffer, int tamanho_buffer)
{
    if (tamanho_buffer <= 0)
    {
        return 0;
    }
    return buffer[0] == DELIMITADOR;
}

int cria_raw_socket(char *nome_interface_rede)
{
    // Cria arquivo para o socket sem qualquer protocolo
    int soquete = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (soquete == -1)
    {
        fprintf(stderr, "Erro ao criar socket: Verifique se você é root!\n");
        exit(-1);
    }

    int ifindex = if_nametoindex(nome_interface_rede);

    struct sockaddr_ll endereco = {0};
    endereco.sll_family = AF_PACKET;
    endereco.sll_protocol = htons(ETH_P_ALL);
    endereco.sll_ifindex = ifindex;
    // Inicializa socket
    if (bind(soquete, (struct sockaddr *)&endereco, sizeof(endereco)) == -1)
    {
        fprintf(stderr, "Erro ao fazer bind no socket\n");
        exit(-1);
    }

    struct packet_mreq mr = {0};
    mr.mr_ifindex = ifindex;
    mr.mr_type = PACKET_MR_PROMISC;
    // Não joga fora o que identifica como lixo: Modo promíscuo
    if (setsockopt(soquete, SOL_PACKET, PACKET_ADD_MEMBERSHIP, &mr, sizeof(mr)) == -1)
    {
        fprintf(stderr, "Erro ao fazer setsockopt: "
                        "Verifique se a interface de rede foi especificada corretamente.\n");
        exit(-1);
    }

    return soquete;
}

// TODO: Fazer o timeout
int envia_mensagem(int soquete, unsigned char *origem,
    unsigned char *destino, struct mensagem m, unsigned short tamanho)
{
    if (soquete == -1)
        return -1;

    struct pacote p;

    criar_pacote(&p, origem, destino, m, tamanho);
    ssize_t num_bytes = send(soquete, &p, sizeof(struct pacote), 0);
    if (num_bytes == -1)
    {
        fprintf(stderr, "Erro ao enviar dados!\n");
        return -1;
    }

    return 0;
}

// recebe a mensagem no soquete com timeout no buffer com o tamanho
int recebe_mensagem(int soquete, int timeoutMillis, char *buffer, int tamanho_buffer)
{
    long long comeco = timestamp();
    struct timeval timeout = {.tv_sec = timeoutMillis / 1000, .tv_usec = (timeoutMillis % 1000) * 1000};
    setsockopt(soquete, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout));
    int bytes_lidos;
    do
    {
        bytes_lidos = recv(soquete, buffer, tamanho_buffer, 0);
        if (protocolo_e_valido(buffer, bytes_lidos))
        {
            return bytes_lidos;
        }
    } while (timestamp() - comeco <= timeoutMillis);
    return 0;
}

// Le e decodifica a mensagem
// int le_mensagem(unsigned char *mensagem)
// {
//     return 0;
// }

// fecha o soquete
int fechar_socket(int soquete)
{
    if (soquete == -1)
    {
        fprintf(stderr, "Erro ao fechar o soquete! Ele não existe\n");
        return -1;
    }
    close(soquete);
    return 0;
}

unsigned short in_cksum(uint16_t *ptr, int nbytes)
{
    register long sum = 0;
    uint16_t oddbyte;
    register uint16_t answer;
    while (nbytes > 1)
    {
        sum += *ptr++;
        nbytes -= 2;
    }
    if (nbytes == 1)
    {
        oddbyte = 0;
        *((unsigned char *)&oddbyte) = *(unsigned char *)ptr;
        sum += oddbyte;
    }
    sum = (sum >> 16) + (sum & 0xffff);
    sum += (sum >> 16);
    answer = ~sum;
    return answer;
}

