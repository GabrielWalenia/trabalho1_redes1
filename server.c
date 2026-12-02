#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <stdint.h>
#include <string.h>
#include <stdint.h>

#include "rede.h"
#include "pacote.h"
#include "funcoes.h"

int inicia_conexao(int meu_socket, char *buf, uint16_t *tamanho_recebido,
                   uint8_t *sequencia, uint8_t *tipo)
{
    ssize_t recebido;
    ssize_t enviado;
    int tentativas = 0;

    do
    {
        enviado = envia_ethernet(meu_socket, buf, 0, 0, inicializacao);
        if (enviado == ERROR)
        {
            fprintf(stderr, "ERRO AO ENVIAR PACOTE DE INICIALIZACAO\n");
        }
        else
        {
            fprintf(stderr, "ESPERANDO RESPOSTA...\n");
            recebido = recebe_ethernet(meu_socket, buf, tamanho_recebido, sequencia, tipo, TIMEOUT);
            if (recebido != ERROR && *tipo == ACK)
            {
                break;
            }
        }
        if (tentativas >= 5) // tenta enviar 5 vezes
        {
            fprintf(stderr, "ERRO AO ENVIAR PACOTE DE INICIALIZACAO, NUMERO DE TENTATIVAS EXCEDIDO\n");

            exit(-1);
        }
        tentativas++;
    } while (enviado == ERROR || recebido == ERROR || *tipo != ACK);

    return NOERROR;
}

int main(int argc, char *argv[])
{
    int meu_socket = cria_raw_socket("veth1");

    uint16_t tamanho;
    uint8_t sequencia = 0;
    uint8_t tipo;

    char dados[TAM_DADOS_MAX] = {0};
    char buf[TAM_DADOS_MAX] = {0};
    if (inicia_conexao(meu_socket, dados, &tamanho, &sequencia, &tipo) == ERROR)
    {
        fprintf(stderr, "ERRO AO INICIAR A CONEXAO\n");
        return -1;
    }

    do
    {
        recebe_ethernet(meu_socket, dados, &tamanho, &sequencia, &tipo, 0);
        if (tipo == fim_transmissao)
        {
            break;
        }

        switch (tipo)
        {
        case cd:

            char *ret = func_CD(dados, buf);
            if (ret)
            {
                memcpy(dados, ret, TAM_DADOS_MAX);
                envia_ethernet(meu_socket, dados, strlen(dados), 0, ACK);
                envia_ethernet(meu_socket, dados, strlen(dados), 0, OK);
            }
            else
            {
                envia_ethernet(meu_socket, dados, 0, 0, NACK);
            }
            break;

        case ls:
            func_LS(NULL);
            break;
        case put:
            func_PUT(meu_socket, NULL);
            break;

        case get:
            func_GET(meu_socket, NULL);
            break;

        case mostrar_tela:
            // print_dir_atual(dados);
            printf("Caminho atual\n");
            envia_ethernet(meu_socket, dados, 0, 0, ACK);
        }

    } while (1);

    envia_ethernet(meu_socket, dados, 0, 0, fim_transmissao);
    printf("Fim\n");
    return 0;
}