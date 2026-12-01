#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/socket.h>

#include "pacote.h"
#include "rede.h"

int aplicar_stuffing(unsigned char *origem, int tam_origem, unsigned char *destino)
{
    int j = 0;
    for (int i = 0; i < tam_origem; i++)
    {
        destino[j] = origem[i];
        j++;
        if (origem[i] == 0x81 || origem[i] == 0x88)
        {
            destino[j] = 0xFF;
            j++;
        }
    }
    return j;
}

int remover_stuffing(unsigned char *origem, int tam_origem, unsigned char *destino)
{
    int j = 0;
    for (int i = 0; i < tam_origem; i++)
    {
        destino[j++] = origem[i];

        if (origem[i] == 0x81 || origem[i] == 0x88)
        {
            if (i + 1 < tam_origem && origem[i + 1] == 0xFF)
            {
                i++;
            }
        }
    }
    return j;
}

unsigned int constroi_crc(unsigned char *data, int len)
{
    unsigned int crc = 0;
    for (int i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (int j = 0; j < 8; j++)
        {
            if (crc & 0x80)
                crc = ((crc << 1) ^ 0x07) & 0xFF;
            else
                crc = (crc << 1) & 0xFF;
        }
    }
    return crc & 0xFF;
}

int criar_pacote(struct pacote *p, unsigned char *origem, unsigned char *destino,
                 unsigned short tamanho, unsigned char *sequencia,
                 unsigned char *tipo, unsigned char *dados)
{
    if (!p)
    {
        fprintf(stderr, "Não existe mensagem para passar\n");
        return -1;
    }

    p->marcador_inicio = DELIMITADOR;
    memcpy(p->endereco_origem, origem, 6);
    memcpy(p->endereco_destino, destino, 6);
    memcpy(&p->sequencia, sequencia, 1);
    memcpy(&p->tipo, tipo, 1);
    memcpy(p->dados, dados, tamanho);

    p->tamanho = tamanho;

    if (tamanho > 0)
    {
        memset(&p->crc, 0, CRC_SIZE);
        memcpy(&p->crc, dados, tamanho);
    }
    unsigned int crc = constroi_crc((unsigned char *)p, tamanho + PREDADOS);
    p->crc = crc;

    return 0;
}
void empacotar(struct pacote *p, char *conteudo, uint16_t tamanho_dados, uint16_t sequencia, uint16_t tipo)
{
    p->marcador_inicio = DELIMITADOR;

    p->sequencia = 0;
    p->tipo = 0;
    p->tamanho = 0;

    p->tamanho = tamanho_dados;
    p->sequencia = (QUATROBITMAX & sequencia);
    p->tipo = (QUATROBITMAX & tipo);

    if (tamanho_dados > 0)
    {
        memset(&p->crc, 0, TAM_DADOS_MAX + CRC_SIZE);
        memcpy(&p->crc, conteudo, tamanho_dados);
    }
    uint32_t crc = constroi_crc((unsigned char *)p, tamanho_dados + PREDADOS);
    p->crc = crc;
}

int desempacotar(struct pacote *p, unsigned char *conteudo, unsigned short *buffer_size, unsigned char *sequencia, unsigned char *tipo)
{
    printf("Entrou na funcao desempacotar\n");
    if (buffer_size)
        (*buffer_size) = (p->tamanho >> 11);

    if (sequencia)
        (*sequencia) = (p->sequencia & (QUATROBITMAX << 5)) >> 5;

    if (tipo)
        (*tipo) = (p->tipo & QUATROBITMAX);

    if (buffer_size)
    {
        memcpy(conteudo, &p->crc, *buffer_size);
        if (p->crc != constroi_crc((unsigned char *)p,
                                   (*buffer_size) + PREDADOS))
        {
            printf("CRC RECEBIDO %d CRC CALCULADO %d\n", p->crc, constroi_crc((unsigned char *)p, (*buffer_size) + PREDADOS));
            perror("ERRO NO CRC\n");
            return -1;
        }
    }
    else
    {
        memcpy(conteudo, &p->crc, CRC_SIZE);

        if (p->crc != constroi_crc((unsigned char *)p, 0 + PREDADOS))
        {
            printf("CRC RECEBIDO %d CRC CALCULADO %d\n", p->crc, constroi_crc((unsigned char *)p, (*buffer_size) + PREDADOS));
            perror("ERRO NO CRC\n");
            *tipo = NACK;
        }
    }

    return 0;
}
// int destruir_pacote(struct pacote *p)
// {
//     return 0;
// }

ssize_t envia_ethernet(int socket, char *buffer, uint16_t buffer_size, uint16_t sequencia, uint16_t tipo)
{
    struct pacote p;
    unsigned char stuffed_pacote[2 * PACOTE_MAX] = {0};
    int tamanho_pacote;

    empacotar(&p, buffer, buffer_size, sequencia, tipo);

    tamanho_pacote = aplicar_stuffing((unsigned char *)&p, (buffer_size + PREDADOS + CRC_SIZE), stuffed_pacote);

    ssize_t enviado = send(socket, &stuffed_pacote, (tamanho_pacote) < 14 ? 14 : (tamanho_pacote), 0);

    return enviado;
}

int recebe_ethernet(int socket, unsigned char *buffer, unsigned short *buffer_size,
                    unsigned char *sequencia, unsigned char *tipo, int timeout)
{
    unsigned char stuffed_pacote[2 * PACOTE_MAX] = {0};
    struct pacote p = {0};
    // int tamanho_pacote = 0;

    ssize_t bytes_lidos = recebe_mensagem(socket, timeout, (char *)&stuffed_pacote,
                                          2 * PACOTE_MAX);

    if (bytes_lidos <= 0)
    {
        memset(buffer, 0, TAM_DADOS_MAX);
        return -1;
    }
    else
    {
        // int tamanho_restaurado =
        remover_stuffing(stuffed_pacote, bytes_lidos, (unsigned char *)&p);
        int retorno = desempacotar(&p, buffer, buffer_size, sequencia, tipo);

        return retorno;
    }
}