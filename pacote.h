#ifndef __PACOTE__
#define __PACOTE__

#define PACOTE_MAX 128
#define TAM_DADOS_MAX 117

#define DELIMITADOR 0X7E

#define PREDADOS 3
#define CRC_SIZE 4

#define TENTATIVAS 5

#define TIMEOUT 5000

#define QUATROBITMAX 0X0F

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

struct mensagem{
    unsigned char sequencial;
    unsigned char tipo;
    unsigned char dados[117];
};

struct pacote
{
    // Daí para usar tem que converter
    unsigned char preambulo[7];
    unsigned char marcador_inicio;
    unsigned char endereco_destino[6];
    unsigned char endereco_origem[6];
    unsigned short tamanho;
    // unsigned char sequencial;
    // unsigned char tipo;
    // dados tem tamanho variado e contém os campos tipo e sequencia
    struct mensagem m;
    unsigned int crc;
};

int criar_pacote(struct pacote *p, unsigned char *origem, unsigned char *destino,
     struct mensagem m, unsigned short tamanho_dados);
int destruir_pacote(struct pacote *p);

int desempacotar(struct pacote *p, unsigned char *conteudo, unsigned short *buffer_size, unsigned char *sequencia, unsigned char *tipo);

int recebe_pacote(int socket, unsigned char *buffer, unsigned short *buffer_size,
    unsigned char *sequencia, unsigned char *tipo, int timeout);

int envia_pacote(int socket, unsigned char *origem, unsigned char *destino,
    struct mensagem m, unsigned short tamanho);
#endif