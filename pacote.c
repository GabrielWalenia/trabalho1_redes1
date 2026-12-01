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

int remover_stuffing(unsigned char *origem, int tam_origem,
                     unsigned char *destino, int tam_max_destino)
{
    int j = 0;
    for (int i = 0; i < tam_origem && j < tam_max_destino; i++)
    {
        destino[j++] = origem[i];
        if ((origem[i] == 0x81 || origem[i] == 0x88) &&
            i + 1 < tam_origem && origem[i + 1] == 0xFF)
            i++;
    }
    return j;
}

uint8_t crc_8_bit_by_bit(unsigned char *data, size_t len)
{
    uint8_t crc = 0x00;
    for (size_t i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (int j = 0; j < 8; j++)
        {
            if (crc & 0x80)
            {
                crc = (crc << 1) ^ 0x07;
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc;
}

void empacotar(struct pacote *p, char *conteudo, uint16_t tamanho_dados,
               uint16_t sequencia, uint16_t tipo)
{
    if (tamanho_dados > TAM_DADOS_MAX)
        tamanho_dados = TAM_DADOS_MAX;

    memset(p, 0, sizeof(*p));
    p->marcador_inicio = DELIMITADOR;
    p->tamanho = tamanho_dados;
    p->sequencia = sequencia & CINCOBITMAX;
    p->tipo = tipo & CINCOBITMAX;

    if (tamanho_dados > 0)
        memcpy(p->dadosCRC, conteudo, tamanho_dados);

    // CRC cobre: tamanho, sequencia, tipo e dados
    p->dadosCRC[tamanho_dados] =
        crc_8_bit_by_bit((unsigned char *)&p->tamanho, PREDADOS + tamanho_dados);
}

int desempacotar(struct pacote *p, unsigned char *conteudo,
                 unsigned short *buffer_size, unsigned char *sequencia,
                 unsigned char *tipo)
{
    uint16_t tam = p->tamanho;

    if (tam > TAM_DADOS_MAX)
        return ERROR;

    uint8_t crc_calc = crc_8_bit_by_bit((unsigned char *)&p->tamanho, PREDADOS + tam);
    uint8_t crc_recv = p->dadosCRC[tam];

    if (crc_recv != crc_calc)
    {
        printf("CRC RECEBIDO %d CRC CALCULADO %d\n", crc_recv, crc_calc);
        if (tipo)
            *tipo = NACK;
        return ERROR;
    }

    if (buffer_size)
        *buffer_size = tam;
    if (sequencia)
        *sequencia = p->sequencia & CINCOBITMAX;
    if (tipo)
        *tipo = p->tipo & CINCOBITMAX;
    memcpy(conteudo, p->dadosCRC, tam);

    return NOERROR;
}
// int destruir_pacote(struct pacote *p)
// {
//     return 0;
// }

ssize_t envia_ethernet(int socket, char *buffer, uint16_t buffer_size,
                       uint16_t sequencia, uint16_t tipo)
{
    struct pacote p;
    unsigned char stuffed_pacote[2 * sizeof(struct pacote)] = {0};

    empacotar(&p, buffer, buffer_size, sequencia, tipo);

    // bytes úteis: tudo até o início dos dados + dados + CRC
    int tam_util = offsetof(struct pacote, dadosCRC) + p.tamanho + CRC_SIZE;
    int tamanho_pacote = aplicar_stuffing((unsigned char *)&p, tam_util, stuffed_pacote);

    // Acho que aqui está errado
    return send(socket, stuffed_pacote, tamanho_pacote < 14 ? 14 : tamanho_pacote, 0);
}

int recebe_ethernet(int socket, unsigned char *buffer, unsigned short *buffer_size,
                    unsigned char *sequencia, unsigned char *tipo, int timeout)
{
    printf("Recebe_ethernet\n");

    unsigned char stuffed_pacote[2 * sizeof(struct pacote)] = {0};
    struct pacote p = {0};

    ssize_t bytes_lidos = recebe_mensagem(socket, timeout, (char *)stuffed_pacote,
                                          sizeof(stuffed_pacote));

    if (bytes_lidos <= 0)
    {
        printf("Bytes lidos: %ld\n", bytes_lidos);
        memset(buffer, 0, TAM_DADOS_MAX);
        return -1;
    }
    else
    {
        // int tamanho_restaurado =
        remover_stuffing(stuffed_pacote, bytes_lidos, (unsigned char *)&p, sizeof(p));
        int retorno = desempacotar(&p, buffer, buffer_size, sequencia, tipo);

        return retorno;
    }
}