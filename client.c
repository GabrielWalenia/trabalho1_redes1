#include <stdio.h>
#include <sys/socket.h>
#include <string.h>
#include <stdlib.h>

#include "rede.h"
#include "pacote.h"

int inicia_conexão(int meu_socket, unsigned char *buf, unsigned short *tamanho_recebido, 
    unsigned char *sequencial, unsigned char *tipo){

    ssize_t recebido;
    ssize_t enviado;
    int tentativas = 1;

    do{
        recebido = recebe_pacote(meu_socket, buf, tamanho_recebido, sequencial, tipo, TIMEOUT);
    }while(recebido == -1 || *tipo != inicializacao);

}
int main(int argc, char *argv[])
{

      FILE *aux;
    char caminho_arquivo[100] = "./recebidos/";
    unsigned short tamanho_recebido;
    unsigned char sequencial, tipo;
    ssize_t codigo_de_retorno;
    ssize_t enviado;
    int pacman_campo_visao = 1;
    int recompensas = 6;
    int pacman_passos = 0;
    int recebeu_dados = 0;
    char direcao;

  // Agora você poderia usar recv() para ler os pacotes...
  char buf[TAM_DADOS_MAX];

    // if(argc < 2){
    //     fprintf(stderr, "USO: ./client <ip_da_maquina>");
    //     return 1;
    // }

    // printf("Origem: %s\n", argv[1]);
    // printf("Destino: %s\n", argv[2]);

    // unsigned char origem[6];
    // unsigned char destino[6];
    // int recebeu_dados = 0;
    // memcpy(origem, argv[1], 6);
    // memcpy(destino, argv[2], 6);

    int sock_fd = cria_raw_socket("veth2");
    // struct mensagem m;

    // m.dados[0] = 'O';
    // m.dados[1] = 'i';
    // m.dados[2] = '\0';
    // m.tipo = txt;
    // m.sequencial = 0;

    // ssize_t enviado = envia_mensagem(sock_fd, origem, destino, m, 3);

    // while(tipo != fim_transmissao){
    //     recebeu_dados = 0;
    // }

    if (inicia_conexão(sock_fd, buf, &tamanho_recebido, &sequencial, &tipo) == -1)
    {
        fprintf(stderr, "ERRO AO INICIAR CONEXAO, ABORTANDO...\n");
        exit(-1);
    }

    fechar_socket(sock_fd);
    return 0;
}
