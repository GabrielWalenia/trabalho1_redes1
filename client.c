#include <stdio.h>
#include <sys/socket.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "rede.h"
#include "pacote.h"
#include "funcoes.h"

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

    char entrada[256];
    char *comando;
    char *argumento;

    uint16_t tamanho;

    while (1)
    {
        printf("ftp> ");
        fflush(stdout);

        if (fgets(entrada, sizeof(entrada), stdin) == NULL)
            break;

        entrada[strcspn(entrada, "\n")] = '\0';

        comando = strtok(entrada, " \t");

        if (comando == NULL)
            continue;

        argumento = strtok(NULL, "");

        // Comandos locais
        if (strcmp(comando, "lls") == 0)
        {
            executa_lls();
        }
        else if (strcmp(comando, "lcd") == 0)
        {
            executa_lcd(argumento);
        }

        // Encerramento local
        else if (strcmp(comando, "exit") == 0 ||
                 strcmp(comando, "quit") == 0)
        {
            envia_ethernet(meu_socket, buf, 0, 0, fim_transmissao);
            break;
        }
        else if (strcmp(comando, "help") == 0)
        {
            printf("USO:\ncd <diretorio>\nls\nget\nput\nlcd\nlls");
        }

        else if (strcmp(comando, "ls") == 0)
        {
            if (argc < 2)
            {
                fprintf(stderr, "Uso: cd <dir>");
                return 1;
            }
            memcpy(buf, argv[1], strlen(argv[1]));
            envia_ethernet(meu_socket, buf, strlen(argv[1]), 0, ls);
            recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
        }
        else if (strcmp(comando, "cd") == 0)
        {
            do
            {
                envia_ethernet(meu_socket, buf, 0, 0, cd);
                recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
            } while (tipo != NACK);
        }
        else if (strcmp(comando, "get") == 0)
        {
            envia_ethernet(meu_socket, buf, 0, 0, get);
            recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
        }
        else if (strcmp(comando, "put") == 0)
        {
            envia_ethernet(meu_socket, buf, 0, 0, put);
            recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
        }
        else if (strcmp(comando, "cwd") == 0)
        {
            envia_ethernet(meu_socket, buf, 0, 0, mostrar_tela);
            recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
            if (tipo == ACK)
            {
                printf("Mensagem recebida com sucesso\n");
            }
        }

        else
        {
            printf("Comando desconhecido: %s\n", comando);
        }
    }

    fechar_socket(meu_socket);
    return 0;
}
