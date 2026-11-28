#ifndef __PACOTE__
#define __PACOTE__

#define DELIMITADOR 0X7E

#define PREDADOS 3
#define TAM_DADOS_MAX 15
#define CRC_SIZE 4

#define TENTATIVAS 5

#define TIMEOUT 5000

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
  direita = 10,
  esquerda = 11,
  cima = 12,
  baixo = 13,
  erros = 15,
  fim_transmissao = 16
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
    unsigned char *dados;
    unsigned int crc;
};

struct pacote *criar_pacote(unsigned char *conteudo, unsigned short tamanho_dados,
    unsigned char sequencia, unsigned char tipo);
int destruir_pacote(struct pacote *p);

#endif