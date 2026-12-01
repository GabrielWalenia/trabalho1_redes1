#ifndef __PACOTE__
#define __PACOTE__

#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>

#define PACOTE_MAX 140
#define TAM_DADOS_MAX 117

#define DELIMITADOR 0X7E

#define PREDADOS 4
#define CRC_SIZE 1

#define TENTATIVAS 5
#define TIMEOUT 5000

#define CINCOBITMAX 0X1F

// Atualizar os tipos
enum tipos
{
    ACK = 0,
    NACK = 1,
    visualizacao = 2,
    inicializacao = 3,
    dados = 4,
    txt = 5,
    jpg = 6,
    mp4 = 7,
    erros = 15,
    fim_transmissao = 16
};

struct pacote
{
    uint8_t marcador_inicio;
    uint8_t endereco_destino[6];
    uint8_t endereco_origem[6];
    uint16_t tamanho;
    uint8_t sequencia;
    uint8_t tipo;
    uint8_t dadosCRC[TAM_DADOS_MAX + CRC_SIZE];
} __attribute__((packed));

// int criar_pacote(struct pacote *p, unsigned char *origem, unsigned char *destino,
//                  unsigned short tamanho, unsigned char *sequencia,
//                  unsigned char *tipo, unsigned char *dados);

int destruir_pacote(struct pacote *p);

void empacotar(struct pacote *p, char *conteudo, uint16_t tamanho_dados, uint16_t sequencia, uint16_t tipo);

int desempacotar(struct pacote *p, unsigned char *conteudo, unsigned short *buffer_size, unsigned char *sequencia, unsigned char *tipo);

int recebe_ethernet(int socket, unsigned char *buffer, unsigned short *buffer_size,
                    unsigned char *sequencia, unsigned char *tipo, int timeout);

// ssize_t envia_ethernet(int socket, unsigned char *origem, unsigned char *destino, char *buffer, uint16_t buffer_size, uint16_t sequencia, uint16_t tipo)
ssize_t envia_ethernet(int socket, char *buffer, uint16_t buffer_size, uint16_t sequencia, uint16_t tipo);

#endif