#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "rede.h"
#include "pacote.h"
#include "funcoes.h"

int inicia_conexao(int meu_socket, unsigned char *buf, uint16_t *tamanho_recebido,
                   uint8_t *sequencia, uint8_t *tipo)
{

    ssize_t recebido;
    ssize_t enviado;
    int tentativas = 1;

    do
    {
        recebido = recebe_ethernet(meu_socket, buf, tamanho_recebido, sequencia, tipo, TIMEOUT);
        // printf("%ld\n", recebido);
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
    if (argc < 2)
    {
        printf("Uso: sudo ./client <interface-de-rede>");
    }
    int meu_socket = cria_raw_socket(argv[1]);

    uint16_t tamanho;
    uint8_t sequencia = 0;
    uint8_t tipo;

    unsigned char dados[TAM_DADOS_MAX] = {0};
    unsigned char buf[TAM_DADOS_MAX] = {0};
    char nome_arquivo[TAM_DADOS_MAX];
    char *ret;
    long tam = 0;
    unsigned char i = 0;
    if (inicia_conexao(meu_socket, dados, &tamanho, &sequencia, &tipo) == ERROR)
    {
        fprintf(stderr, "ERRO AO INICIAR A CONEXAO\n");
        return -1;
    }

    do
    {
        memset(dados, 0, TAM_DADOS_MAX);
        recebe_ethernet(meu_socket, dados, &tamanho, &sequencia, &tipo, 0);
        if (tipo == fim_transmissao)
        {
            break;
        }

        switch (tipo)
        {
        case cd:

            // printf("Dados: %s\n", dados);
            ret = func_CD((char *)dados, (char *)buf, sizeof(buf));
            if (ret != NULL)
            {
                printf("Diretorio alterado: %s\n", ret);

                memset(dados, 0, sizeof(dados));
                snprintf((char *)dados, sizeof(dados), "%s", ret);

                envia_ethernet(meu_socket, dados, strlen((char *)dados) + 1, sequencia, OK);
            }
            else
            {
                envia_ethernet(meu_socket, dados, 0, sequencia, NACK);
            }
            break;

        case ls:

            DIR *diretorio;
            struct dirent *entrada;
            // char *param = strtok((char *)dados, " ");
            // bool l_flag = false;
            // bool a_flag = false;

            // if (param != NULL)
            // {
            //     if (strcmp(param, "-l") == 0)
            //     {
            //         l_flag = true;
            //     }
            //     if (strcmp(param, "-a") == 0)
            //     {
            //         a_flag = true;
            //     }
            // }

            buf[0] = '\0';

            diretorio = opendir(".");

            if (diretorio == NULL)
            {
                perror("Erro ao abrir diretorio");
                break;
            }

            i = 0;
            while ((entrada = readdir(diretorio)) != NULL)
            {
                if (i >= 16)
                    i = 0;

                memset(dados, 0, sizeof(dados));

                // snprintf((char *)dados, sizeof(dados), "%s", entrada->d_name);
                memcpy((char *)dados, entrada->d_name, sizeof(dados));
                envia_ethernet(meu_socket,
                               dados,
                               strlen((char *)dados) + 1,
                               i,
                               texto_ls);
                // memset(dados, 0, TAM_DADOS_MAX);
                recebe_ethernet(meu_socket, dados, &tamanho, &sequencia, &tipo, 0);
                if (tipo == NACK)
                {
                    seekdir(diretorio, -sizeof(entrada->d_name));
                }
                else
                {
                    i++;
                }
                // printf("%s\n", entrada->d_name);
            }

            closedir(diretorio);

            envia_ethernet(
                meu_socket,
                dados,
                0,
                0,
                fim_transmissao);

            break;

        case put:

            snprintf(nome_arquivo, sizeof(nome_arquivo), "%s", dados);

            envia_ethernet(meu_socket, buf, 0, 0, OK);

            // Enviar nack caso erro

            recebe_ethernet(meu_socket, dados, &tamanho, &sequencia, &tipo, 0);

            long tam_arquivo = 0;
            memcpy(&tam_arquivo, dados, sizeof(tam_arquivo));
            // printf("Tamanho do arquivo: %ld bytes\n", tam_arquivo);

            envia_ethernet(meu_socket, buf, 0, 0, OK);
            FILE *arquivo = fopen(nome_arquivo, "wb");

            if (arquivo == NULL)
            {
                perror("Erro ao criar arquivo AQUI!");
                envia_ethernet(meu_socket, buf, 0, 0, NACK);
                break;
            }

            fseek(arquivo, 0, SEEK_SET);

            while (1)
            {
                // printf("Entrou aqui\n");
                recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
                if (tipo == fim_transmissao)
                {
                    break;
                }

                if (tipo == dados_arquivo)
                {
                    fwrite(buf, 1, tamanho, arquivo);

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
            fclose(arquivo);
            break;

        case get:

            memcpy(nome_arquivo, dados, strlen((char *)dados));

            tam = retorna_tamanho((char *)dados);

            memset(dados, 0, TAM_DADOS_MAX);

            if (tam < 0)
            {
                envia_ethernet(meu_socket, dados, 0, sequencia, NACK);
            }
            else
            {
                // Pode ter um bug de sequencia aqui
                memcpy(dados, &tam, sizeof(tam));

                envia_ethernet(
                    meu_socket,
                    dados,
                    sizeof(tam),
                    sequencia,
                    tamanho_arquivo);
                memset(dados, 0, TAM_DADOS_MAX);
                recebe_ethernet(meu_socket, dados, &tamanho, &sequencia, &tipo, 0);

                if (tipo == OK)
                {
                    FILE *arquivo = fopen(nome_arquivo, "rb");

                    if (arquivo == NULL)
                    {
                        perror("Erro ao abrir arquivo");
                        envia_ethernet(meu_socket, dados, 0, sequencia, NACK);
                        break;
                    }

                    unsigned char buffer[117];
                    i = 0;
                    size_t bytes_lidos;

                    while ((bytes_lidos = fread(buffer, 1, sizeof(buffer), arquivo)) > 0)
                    {
                        if (i >= 16)
                            i = 0;

                        if (bytes_lidos < sizeof(buffer))
                        {
                            envia_ethernet(meu_socket, buffer, bytes_lidos, i, dados_arquivo);
                            memset(dados, 0, TAM_DADOS_MAX);
                            recebe_ethernet(meu_socket, dados, &tamanho, &sequencia, &tipo, 0);
                            if (tipo == NACK)
                            {
                                fseek(arquivo, -bytes_lidos, SEEK_CUR);
                                continue;
                            }
                            else
                            {
                                i++;
                            }
                            envia_ethernet(meu_socket, buffer, 0, 0, fim_transmissao);
                            break;
                        }

                        envia_ethernet(meu_socket, buffer, bytes_lidos, i, dados_arquivo);
                        recebe_ethernet(meu_socket, dados, &tamanho, &sequencia, &tipo, 0);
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
                    printf("ERRO!\n");
                }
            }

            break;

        case mostrar_tela:

            memset(dados, 0, sizeof(dados));

            if (print_dir_atual((char *)dados, sizeof(dados)) == ERROR)
            {
                envia_ethernet(meu_socket, dados, 0, sequencia, NACK);
                break;
            }

            // printf("Caminho atual: %s\n", dados);

            envia_ethernet(meu_socket, dados, strlen((char *)dados) + 1, sequencia, OK);
        }
    } while (1);

    envia_ethernet(meu_socket, dados, 0, 0, fim_transmissao);
    // printf("Fim\n");
    return 0;
}