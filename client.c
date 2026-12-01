#include <stdio.h>
#include <sys/socket.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "rede.h"
#include "pacote.h"

int inicia_conexão(int meu_socket, unsigned char *buf, uint16_t *tamanho_recebido, uint8_t *sequencia, uint8_t *tipo)
{

    ssize_t recebido;
    ssize_t enviado;
    int tentativas = 1;

    do
    {
        recebido = recebe_ethernet(meu_socket, buf, tamanho_recebido, sequencia, tipo, TIMEOUT);
        printf("%d\n", recebido);
        if (recebido == ERROR)
        {
            fprintf(stderr, "ERRO AO ENVIAR PACOTE DE INICIALIZACAO\n");
        }
        else if (recebido != ERROR && *tipo == inicializacao)
        {
            break;
        }

        if (tentativas >= 5)
        {
            fprintf(stderr, "limite de timeouts excedido\n");
            return -1;
        }
        tentativas++;
    } while (recebido == ERROR || *tipo != inicializacao);

    enviado = envia_ethernet(meu_socket, buf, 0, 0, ACK);
    if (enviado == ERROR)
    {
        printf("Erro ao enviar ACK\n");
        return ERROR;
    }
    else
    {
        printf("ACK enviado, inicializacao confirmada!\n");
    }
    return NOERROR;
}

int main(int argc, char *argv[])
{

    FILE *aux;
    char caminho_arquivo[100] = "./recebidos/";
    uint16_t tamanho_recebido;
    uint8_t sequencia, tipo;
    ssize_t codigo_de_retorno = 0;
    // ssize_t enviado;
    int recebeu_dados = 0;

    unsigned char buf[TAM_DADOS_MAX];

    int meu_socket = cria_raw_socket("veth2");

    if (inicia_conexão(meu_socket, buf, &tamanho_recebido, &sequencia, &tipo) == ERROR)
    {
        fprintf(stderr, "ERRO AO INICIAR CONEXAO, ABORTANDO...\n");
        exit(-1);
    }

    while (tipo != fim_transmissao)
    {
        if (codigo_de_retorno == ERROR)
        {
            continue;
        }

        if (tipo == fim_transmissao)
        {
            break;
        }
        switch (tipo)
        {
        case txt:
            strcat(caminho_arquivo, buf);
            aux = fopen(caminho_arquivo, "wb");

            if (!aux)
            {
                perror("ERRO AO ABRIR NOVO ARQUIVO");
                break;
            }
            recebeu_dados = 1;
            recebe_ethernet(meu_socket, buf, &tamanho_recebido, &sequencia, &tipo, TIMEOUT);
            fwrite(buf, tamanho_recebido, 1, aux);
            while (tamanho_recebido == TAM_DADOS_MAX)
            {
                envia_ethernet(meu_socket, buf, 0, 0, ACK);
                recebe_ethernet(meu_socket, buf, &tamanho_recebido, &sequencia, &tipo, TIMEOUT);
                fwrite(buf, tamanho_recebido, 1, aux);
            }

            envia_ethernet(meu_socket, buf, 0, 0, ACK);
            fclose(aux);
            memset(caminho_arquivo, 0, 100);
            strcpy(caminho_arquivo, "./recebidos/");
            break;

        case jpg:
            strcat(caminho_arquivo, buf);
            aux = fopen(caminho_arquivo, "wb");

            if (!aux)
            {
                perror("ERRO AO ABRIR NOVO ARQUIVO");
                break;
            }
            recebeu_dados = 1;
            recebe_ethernet(meu_socket, buf, &tamanho_recebido, &sequencia, &tipo, TIMEOUT);
            fwrite(buf, tamanho_recebido, 1, aux);
            while (tamanho_recebido == TAM_DADOS_MAX)
            {
                envia_ethernet(meu_socket, buf, 0, 0, ACK);
                recebe_ethernet(meu_socket, buf, &tamanho_recebido, &sequencia, &tipo, TIMEOUT);
                fwrite(buf, tamanho_recebido, 1, aux);
            }
            envia_ethernet(meu_socket, buf, 0, 0, ACK);
            fclose(aux);
            memset(caminho_arquivo, 0, 100);
            strcpy(caminho_arquivo, "./recebidos/");
            break;
        case mp4:
            strcat(caminho_arquivo, buf);
            aux = fopen(caminho_arquivo, "wb");

            if (!aux)
            {
                perror("ERRO AO ABRIR NOVO ARQUIVO");
                break;
            }
            recebeu_dados = 1;
            recebe_ethernet(meu_socket, buf, &tamanho_recebido, &sequencia, &tipo, TIMEOUT);
            fwrite(buf, tamanho_recebido, 1, aux);
            while (tamanho_recebido == TAM_DADOS_MAX)
            {
                envia_ethernet(meu_socket, buf, 0, 0, ACK);
                recebe_ethernet(meu_socket, buf, &tamanho_recebido, &sequencia, &tipo, TIMEOUT);
                fwrite(buf, tamanho_recebido, 1, aux);
            }
            envia_ethernet(meu_socket, buf, 0, 0, ACK);
            fclose(aux);
            memset(caminho_arquivo, 0, 100);
            strcpy(caminho_arquivo, "./recebidos/");
            break;

        default:
            break;
        }
    }

    fechar_socket(meu_socket);
    return 0;
}
