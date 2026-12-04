#ifndef __PACOTE__
#define __PACOTE__

#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>

#define DELIMITADOR 0X7E

#define TAM_DADOS_MIN 45
#define TAM_DADOS_MAX 117
#define CRC_SIZE 4
#define CABECALHO 16 // marcador(1) + dest(6) + orig(6) + tamanho(2) + seq/tipo(1)
#define PREDADOS 3   // parte do cabeçalho coberta pelo CRC: tamanho(2) + seq/tipo(1)

#define PACOTE_MAX (CABECALHO + TAM_DADOS_MAX + CRC_SIZE) // 137

#define TENTATIVAS 5
#define TIMEOUT 5000

#define QUATROBITMAX 0X0F

enum tipos
{
    ACK = 0,
    NACK = 1,
    ERRO = 2,
    cd = 3,
    ls = 4,
    get = 5,
    put = 6,
    OK = 8,
    fim_transmissao = 9,
    inicializacao = 10,
    mostrar_tela = 12,
    dados_arquivo = 13,
    tamanho_arquivo = 14,
    texto_ls = 15
};

struct pacote
{
    uint8_t marcador_inicio;
    uint8_t endereco_destino[6];
    uint8_t endereco_origem[6];
    uint16_t tamanho;
    uint8_t seq_tipo;
    uint8_t dadosCRC[TAM_DADOS_MAX + CRC_SIZE];
} __attribute__((packed));

// int criar_pacote(struct pacote *p, unsigned char *origem, unsigned char *destino,
//                  unsigned short tamanho, unsigned char *sequencia,
//                  unsigned char *tipo, unsigned char *dados);

void empacotar(struct pacote *p, unsigned char *conteudo, uint16_t tamanho_dados,
               uint16_t sequencia, uint16_t tipo);

int desempacotar(struct pacote *p, unsigned char *conteudo, unsigned short *buffer_size,
                 unsigned char *sequencia, unsigned char *tipo);

int recebe_ethernet(int socket, unsigned char *buffer, unsigned short *buffer_size,
                    unsigned char *sequencia, unsigned char *tipo, int timeout);

ssize_t envia_ethernet(int socket, unsigned char *buffer, uint16_t buffer_size,
                       uint16_t sequencia, uint16_t tipo);
#endif