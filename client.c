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

    long tam;

    uint16_t tamanho;

    while (1)
    {
        printf("ftp> ");
        fflush(stdout);

        if (fgets(entrada, sizeof(entrada), stdin) == NULL)
            break;

        entrada[strcspn(entrada, "\n")] = '\0';

        comando = strtok(entrada, " ");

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
            memset(buf, 0, sizeof(buf));

            envia_ethernet(meu_socket, buf, 0, 0, ls);

            // if (tipo == OK)
            // {
            //     printf("Mostrando conteudo: \n");
            //     printf("%s\n", buf);
            // }
            // else if (tipo == NACK)
            // {
            //     printf("Erro: nao foi possivel mostrar o conteudo.\n");
            // }
            // else
            // {
            //     printf("Resposta inesperada do servidor.\n");
            // }

            do
            {
                recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
                if (tipo != NACK && tipo != ERRO)
                {
                    printf("%s\n", buf);
                    envia_ethernet(meu_socket, buf, 0, 0, ACK);
                }
                else
                    envia_ethernet(meu_socket, buf, 0, 0, NACK);
            } while (tipo != fim_transmissao);
        }

        else if (strcmp(comando, "cd") == 0)
        {
            if (argumento == NULL || strlen(argumento) == 0)
            {
                printf("Uso: cd <diretorio>\n");
                continue;
            }
            memset(buf, 0, sizeof(buf));

            envia_ethernet(
                meu_socket,
                argumento,
                strlen(argumento) + 1,
                0,
                cd);

            recebe_ethernet(
                meu_socket,
                buf,
                &tamanho,
                &sequencia,
                &tipo,
                TIMEOUT);
            if (tipo == OK)
            {
                printf("Diretorio alterado com sucesso!\n");
                printf("Novo diretorio: %s\n", buf);
            }
            else if (tipo == NACK)
            {
                printf("Erro: nao foi possivel alterar o diretorio.\n");
            }
            else
            {
                printf("Resposta inesperada do servidor.\n");
            }
        }

        else if (strcmp(comando, "get") == 0)
        {

            if (argumento == NULL || strlen(argumento) == 0)
            {
                printf("Uso: get <arquivo>\n");
                continue;
            }
            memset(buf, 0, sizeof(buf));

            envia_ethernet(
                meu_socket,
                argumento,
                strlen(argumento) + 1,
                0,
                get);
            recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);

            if (tipo == NACK)
            {
                printf("%d\n", tipo);
                printf("ERRO\n");
                continue;
            }

            long tam_arquivo = 0;
            memcpy(&tam_arquivo, buf, sizeof(tam_arquivo));

            printf("Tamanho do arquivo: %ld bytes\n", tam_arquivo);
            envia_ethernet(meu_socket, buf, 0, 0, OK);

            FILE *arquivo = fopen(argumento, "wb");

            if (arquivo == NULL)
            {
                perror("Erro ao criar arquivo");
                return -1;
            }

            // fseek(arquivo, 0, SEEK_SET);
            // while (!feof(documento))
            // {
            //     bytes = fread(buffer, 1, BUFFER_SIZE, documento);
            //     fwrite(buffer, 1, bytes, biblioteca);
            // }
            fseek(arquivo, 0, SEEK_SET);

            while (tipo != fim_transmissao)
            {
                recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
                if (tipo != NACK || tipo != ERRO)
                {
                    fwrite(buf, tamanho, 1, arquivo);
                    envia_ethernet(meu_socket, buf, 0, 0, ACK);
                }
                else
                    envia_ethernet(meu_socket, buf, 0, 0, NACK);
                // bytes = fread(buffer, 1, BUFFER_SIZE, documento);
                //     fwrite(buffer, 1, bytes, biblioteca);
            }
        }
        else if (strcmp(comando, "put") == 0)
        {
            if (argumento == NULL || strlen(argumento) == 0)
            {
                printf("Uso: put <arquivo>\n");
                continue;
            }
            memset(buf, 0, sizeof(buf));

            envia_ethernet(
                meu_socket,
                argumento,
                strlen(argumento) + 1,
                0,
                put);
            recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);

            if (tipo != OK)
            {
                printf("ERRO\n");
                continue;
            }

            tam = retorna_tamanho(argumento);

            memcpy(buf, &tam, sizeof(tam));

            envia_ethernet(
                meu_socket,
                buf,
                sizeof(tam),
                sequencia,
                tamanho_arquivo);

            recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, 0);

            if (tipo == OK)
            {
                FILE *arquivo = fopen(argumento, "rb");

                if (arquivo == NULL)
                {
                    perror("Erro ao abrir arquivo");
                    envia_ethernet(meu_socket, buf, 0, sequencia, NACK);
                    break;
                }

                unsigned char buffer[117];
                unsigned char i = 0;
                size_t bytes_lidos;

                while ((bytes_lidos = fread(buffer, 1, sizeof(buffer), arquivo)) > 0)
                {
                    if (i >= 16)
                        i = 0;

                    // Envia dados ou não?
                    if (feof(arquivo))
                    {
                        envia_ethernet(meu_socket, buf, 0, 0, fim_transmissao);
                        // recebe_ethernet(meu_socket, dados, &tamanho, &sequencia, &tipo, 0);
                    }

                    envia_ethernet(meu_socket, buffer, sizeof(buffer), i, dados_arquivo);
                    recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, 0);
                    if (tipo == NACK)
                    {
                        fseek(arquivo, -bytes_lidos, SEEK_CUR);
                    }
                    else
                    {
                        i++;
                    }
                }
            }
            else
            {
                printf("ERRO\n");
            }
        }

        else if (strcmp(comando, "cwd") == 0)
        {
            envia_ethernet(meu_socket, buf, 0, 0, mostrar_tela);
            recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
            if (tipo == OK)
            {
                printf("Caminho no servidor %s\n", buf);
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
