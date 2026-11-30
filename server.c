#include <stdio.h>
#include <sys/socket.h>
#include <stdint.h>
#include <string.h>
#include "rede.h"
#include "pacote.h"

int inicia_conexão(int meu_socket, char *buf, uint16_t *tamanho_recebido, uint16_t *sequencia, uint16_t *tipo)
{
    ssize_t recebido;
	ssize_t enviado;
	int tentativas = 0;
    do
	{
        enviado = envia_pacote(meu_socket, buf, 0, 0, inicializacao);

    }while(enviado == ERROR || recebido == ERROR || *tipo != ACK);

    return NOERROR;
}
int main(int argc, char *argv[])
{

    // uint16_t buffer_size;
	// uint16_t sequencia = 0;
	// uint16_t tipo;
    // int bytes_lidos = 0;

	// char dados[117] = {0};
    // char origem[6];
    // char destino[6];

    // int sock_fd = cria_raw_socket("veth1");
    // struct pacote p;
    

    // do
    // {
    //     bytes_lidos = recv(sock_fd, &p, sizeof(struct pacote), 0);
    // } while (bytes_lidos <= 0);
    // printf("Executou1!\n");

    // memcpy(dados, p.m.dados, 3);
    // memcpy(origem, p.endereco_origem, 6);
    // memcpy(destino, p.endereco_destino, 6);
    // printf("%s\n", origem);
    // printf("%s\n", p.endereco_destino);
    // printf("%s\n", dados);
    // printf("%d\n", p.crc);

    // fechar_socket(sock_fd);


    return 0;
}