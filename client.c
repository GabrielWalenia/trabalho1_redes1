#include <stdio.h>
#include <sys/socket.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "rede.h"
#include "pacote.h"
#include "funcoes.h"

#define TENTATIVAS 5

int inicia_conexão(int meu_socket, unsigned char *buf, uint16_t *tamanho_recebido, uint8_t *sequencia, uint8_t *tipo)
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

    if (argc < 2)
    {
        printf("Uso: sudo ./client <interface-de-rede>");
    }

    uint16_t tamanho_recebido;
    uint8_t sequencia, tipo;

    // Para o timeout
    ssize_t recebido;
    int tentativas = 0;

    unsigned char buf[TAM_DADOS_MAX];

    int meu_socket = cria_raw_socket(argv[1]);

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

        // Encerramento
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
            char *parametros = (argumento != NULL) ? argumento : "";

            tentativas = 0;
            int concluido = 0;

            while (tentativas < TENTATIVAS && !concluido)
            {
                memset(buf, 0, sizeof(buf));

                envia_ethernet(
                    meu_socket,
                    (unsigned char *)parametros,
                    strlen(parametros) + 1,
                    0,
                    ls);

                while (1)
                {
                    recebido = recebe_ethernet(
                        meu_socket,
                        buf,
                        &tamanho,
                        &sequencia,
                        &tipo,
                        TIMEOUT);

                    // Timeout
                    if (recebido == ERROR)
                    {
                        tentativas++;
                        printf("Timeout atingido - tentativa %d\n", tentativas);
                        break;
                    }

                    if (tipo == fim_transmissao)
                    {
                        concluido = 1;
                        break;
                    }

                    if (tipo == texto_ls)
                    {
                        printf("%s\n", buf);

                        envia_ethernet(
                            meu_socket,
                            buf,
                            0,
                            sequencia,
                            ACK);
                    }
                    else
                    {
                        envia_ethernet(
                            meu_socket,
                            buf,
                            0,
                            sequencia,
                            NACK);
                    }
                }
            }

            if (!concluido)
            {
                fprintf(stderr,
                        "ERRO AO EXECUTAR O COMANDO: NUMERO DE TENTATIVAS EXCEDIDO\n");
            }
        }

        else if (strcmp(comando, "cd") == 0)
        {
            if (argumento == NULL || strlen(argumento) == 0)
            {
                printf("Uso: cd <diretorio>\n");
                continue;
            }
            memset(buf, 0, sizeof(buf));

            do
            {
                envia_ethernet(
                    meu_socket,
                    (unsigned char *)argumento,
                    strlen(argumento) + 1,
                    0,
                    cd);

                recebido = recebe_ethernet(
                    meu_socket,
                    buf,
                    &tamanho,
                    &sequencia,
                    &tipo,
                    TIMEOUT);

                // if (recebido != ERROR && *tipo == ACK)
                // {
                //     break;
                // }
                if (tipo == OK)
                {
                    printf("Diretorio alterado com sucesso!\n");
                    printf("Novo diretorio: %s\n", buf);
                    break;
                }
                else
                {
                    printf("Erro: nao foi possivel alterar o diretorio.\n");
                }

                if (tentativas >= TENTATIVAS)
                {
                    fprintf(stderr, "ERRO AO EXECUTAR O COMANDO, NUMERO DE TENTATIVAS EXCEDIDO\n");

                    exit(-1);
                }
                tentativas++;
                printf("Timeout atingido - tentativa %d", tentativas);
            } while (recebido == ERROR);
        }

        else if (strcmp(comando, "get") == 0)
        {
            memset(buf, 0, TAM_DADOS_MAX);
            if (argumento == NULL || strlen(argumento) == 0)
            {
                printf("Uso: get <arquivo>\n");
                continue;
            }

            do
            {
                envia_ethernet(
                    meu_socket,
                    (unsigned char *)argumento,
                    strlen(argumento) + 1,
                    0,
                    get);
                memset(buf, 0, TAM_DADOS_MAX);
                recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);

                if (tipo == NACK)
                {
                    printf("%d\n", tipo);
                    printf("ERRO\n");
                    continue;
                }

                if (recebido == ERROR)
                {
                    tentativas++;
                    printf("Timeout atingido - tentativa %d\n", tentativas);
                }
                if (tentativas >= TENTATIVAS)
                {
                    fprintf(stderr, "ERRO AO EXECUTAR O COMANDO, NUMERO DE TENTATIVAS EXCEDIDO\n");

                    exit(-1);
                }
            } while (recebido == ERROR);

            tentativas = 0;
            // tentativas++;
            //  printf("Timeout atingido - tentativa %d", tentativas);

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

            fseek(arquivo, 0, SEEK_SET);
            while (tipo != fim_transmissao)
            {
                do
                {
                    memset(buf, 0, TAM_DADOS_MAX);
                    recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);

                    if (recebido == ERROR)
                    {
                        tentativas++;
                        printf("Timeout atingido - tentativa %d\n", tentativas);
                    }
                    else if (tipo == dados_arquivo)
                    {
                        fwrite(buf, 1, tamanho, arquivo);
                        envia_ethernet(meu_socket, buf, 0, sequencia, ACK);
                    }
                    else if (tipo == fim_transmissao)
                    {
                        break;
                    }
                    else
                    {
                        envia_ethernet(meu_socket, buf, 0, sequencia, NACK);
                    }

                    if (tentativas >= TENTATIVAS)
                    {
                        fprintf(stderr, "ERRO AO EXECUTAR O COMANDO, NUMERO DE TENTATIVAS EXCEDIDO\n");

                        exit(-1);
                    }
                } while (recebido == ERROR);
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

            do
            {
                envia_ethernet(meu_socket,
                               (unsigned char *)argumento,
                               strlen(argumento) + 1,
                               0,
                               put);
                memset(buf, 0, TAM_DADOS_MAX);
                recebido = recebe_ethernet(meu_socket,
                                           buf,
                                           &tamanho,
                                           &sequencia,
                                           &tipo,
                                           TIMEOUT);
                if (recebido == ERROR)
                {
                    printf("Timeout excedido - tentativa %d", tentativas);
                    tentativas++;
                }

                if (tentativas >= TENTATIVAS)
                {
                    fprintf(stderr, "Erro ao executar o comando, Número de tentativas excedido!\n");
                }

            } while (recebido == ERROR);

            tentativas = 0;

            long tam = retorna_tamanho(argumento);

            memset(buf, 0, TAM_DADOS_MAX);
            memcpy(buf, &tam, sizeof(tam));

            do
            {
                envia_ethernet(meu_socket, buf, sizeof(tam), 0, tamanho_arquivo);
                memset(buf, 0, TAM_DADOS_MAX);
                recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);

            } while (recebido == ERROR);

            if (tipo == OK)
            {
                FILE *arquivo = fopen(argumento, "rb");

                if (arquivo == NULL)
                {
                    perror("Erro ao abrir arquivo");
                    exit(1);
                }

                unsigned char i = 0;
                unsigned char buffer[TAM_DADOS_MAX];
                size_t bytes_lidos;

                while ((bytes_lidos = fread(buffer, 1, sizeof(buffer), arquivo)) > 0)
                {
                    if (i >= 16)
                    {
                        i = 0;
                    }

                    do
                    {
                        envia_ethernet(meu_socket, buffer, bytes_lidos, i, dados_arquivo);
                        memset(buf, 0, TAM_DADOS_MAX);
                        recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
                        if (tipo == NACK)
                        {
                            fseek(arquivo, -bytes_lidos, SEEK_CUR);
                        }
                        else
                        {
                            i++;
                        }
                    } while (recebido == ERROR);
                }
                envia_ethernet(meu_socket, buf, 0, 0, fim_transmissao);
            }
            else
            {
                perror("Erro na execução!\n");
                exit(1);
            }
        }

        else if (strcmp(comando, "cwd") == 0)
        {
            do
            {
                envia_ethernet(meu_socket, buf, 0, 0, mostrar_tela);
                recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
                if (tipo == OK)
                {
                    printf("Caminho no servidor %s\n", buf);
                    printf("Mensagem recebida com sucesso\n");
                }
            } while (recebido == ERROR);
        }

        else
        {
            printf("Comando desconhecido: %s\n", comando);
        }
    }

    fechar_socket(meu_socket);
    return 0;
}
