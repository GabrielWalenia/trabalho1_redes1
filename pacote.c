#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "pacote.h"
struct pacote *criar_pacote(unsigned char *conteudo, unsigned short tamanho_dados,
    unsigned char sequencia, unsigned char tipo)
{
    if (!conteudo)
    {
        fprintf(stderr, "Não existe mensagem para passar\n");
        return NULL;
    }

    struct pacote *p = malloc(sizeof(struct pacote));
    
    p->marcador_inicio = DELIMITADOR;

    if (tamanho_dados > 0)
    {
        memset(&p->crc, 0, CRC_SIZE);
        memcpy(&p->crc, conteudo, tamanho_dados);
    }
    // uint8_t crc = crc_8_bit_by_bit((unsigned char *)pacote, tamanho_dados + PREDADOS_KERMIT);
    // pacote->dadosCRC[tamanho_dados] = crc;

    return p;
}
int destruir_pacote(struct pacote *p)
{
}