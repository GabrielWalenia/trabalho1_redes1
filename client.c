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

    FILE *aux;
    char caminho_arquivo[100] = "./recebidos/";
    uint16_t tamanho_recebido;
    uint8_t sequencia, tipo;

    // Para o timeout
    ssize_t recebido;
    ssize_t enviado;
    int tentativas = 0;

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

        // else if (strcmp(comando, "ls") == 0)
        // {
        //     const char *parametros = (argumento != NULL) ? argumento : "";

        //     memset(buf, 0, sizeof(buf));
        //     do
        //     {
        //         envia_ethernet(
        //             meu_socket,
        //             (char *)parametros,
        //             strlen(parametros) + 1,
        //             0,
        //             ls);

        //         // Acho que aqui tem um erro de lógica
        //         do
        //         {
        //             recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
        //             if (tipo != NACK && tipo != ERRO)
        //             {
        //                 printf("%s\n", buf);
        //                 envia_ethernet(meu_socket, buf, 0, 0, ACK);
        //             }
        //             else
        //                 envia_ethernet(meu_socket, buf, 0, 0, NACK);
        //         } while (tipo != fim_transmissao);

        //         if (tentativas >= TENTATIVAS)
        //         {
        //             fprintf(stderr, "ERRO AO EXECUTAR O COMANDO, NUMERO DE TENTATIVAS EXCEDIDO\n");

        //             exit(-1);
        //         }
        //         tentativas++;
        //         printf("Timeout atingido - tentativa %d", tentativas);
        //     } while (recebido == ERROR);
        // }

        else if (strcmp(comando, "ls") == 0)
        {
            const char *parametros = (argumento != NULL) ? argumento : "";

            tentativas = 0;
            int concluido = 0;

            while (tentativas < TENTATIVAS && !concluido)
            {
                memset(buf, 0, sizeof(buf));

                envia_ethernet(
                    meu_socket,
                    (char *)parametros,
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
                    argumento,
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

        // else if (strcmp(comando, "get") == 0)
        // {

        //     if (argumento == NULL || strlen(argumento) == 0)
        //     {
        //         printf("Uso: get <arquivo>\n");
        //         continue;
        //     }
        //     memset(buf, 0, sizeof(buf));
        //     do
        //     {
        //         envia_ethernet(
        //             meu_socket,
        //             argumento,
        //             strlen(argumento) + 1,
        //             0,
        //             get);
        //         recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);

        //         if (tipo == NACK)
        //         {
        //             printf("%d\n", tipo);
        //             printf("ERRO\n");
        //             continue;
        //         }

        //         if (tentativas >= TENTATIVAS)
        //         {
        //             fprintf(stderr, "ERRO AO EXECUTAR O COMANDO, NUMERO DE TENTATIVAS EXCEDIDO\n");

        //             exit(-1);
        //         }
        //         tentativas++;
        //         printf("Timeout atingido - tentativa %d", tentativas);

        //     } while (recebido == ERROR);

        //     // depois que passou daqui as tentativas ficam igual a zero
        //     tentativas = 0;

        //     long tam_arquivo = 0;
        //     memcpy(&tam_arquivo, buf, sizeof(tam_arquivo));

        //     printf("Tamanho do arquivo: %ld bytes\n", tam_arquivo);
        //     envia_ethernet(meu_socket, buf, 0, 0, OK);

        //     FILE *arquivo = fopen(argumento, "wb");

        //     if (arquivo == NULL)
        //     {
        //         perror("Erro ao criar arquivo");
        //         return -1;
        //     }

        //     // fseek(arquivo, 0, SEEK_SET);
        //     // while (!feof(documento))
        //     // {
        //     //     bytes = fread(buffer, 1, BUFFER_SIZE, documento);
        //     //     fwrite(buffer, 1, bytes, biblioteca);
        //     // }
        //     fseek(arquivo, 0, SEEK_SET);
        //     do
        //     {
        //         while (tipo != fim_transmissao)
        //         {
        //             recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);
        //             if (tipo != NACK || tipo != ERRO)
        //             {
        //                 fwrite(buf, tamanho, 1, arquivo);
        //                 envia_ethernet(meu_socket, buf, 0, 0, ACK);
        //             }
        //             else
        //                 envia_ethernet(meu_socket, buf, 0, 0, NACK);
        //             // bytes = fread(buffer, 1, BUFFER_SIZE, documento);
        //             //     fwrite(buffer, 1, bytes, biblioteca);
        //         }

        //         if (tentativas >= TENTATIVAS)
        //         {
        //             fprintf(stderr, "ERRO AO EXECUTAR O COMANDO, NUMERO DE TENTATIVAS EXCEDIDO\n");

        //             exit(-1);
        //         }
        //         tentativas++;
        //         printf("Timeout atingido - tentativa %d", tentativas);
        //     } while (recebido == ERROR);
        // }

        else if (strcmp(comando, "get") == 0)
        {
            if (argumento == NULL || strlen(argumento) == 0)
            {
                printf("Uso: get <arquivo>\n");
                continue;
            }

            long tam_arquivo = 0;
            int sucesso = 0;
            tentativas = 0;

            // ETAPA 1: Solicitar o arquivo e receber seu tamanho
            while (tentativas < TENTATIVAS)
            {
                memset(buf, 0, sizeof(buf));

                envia_ethernet(
                    meu_socket,
                    argumento,
                    strlen(argumento) + 1,
                    0,
                    get);

                recebido = recebe_ethernet(
                    meu_socket,
                    buf,
                    &tamanho,
                    &sequencia,
                    &tipo,
                    TIMEOUT);

                if (recebido == ERROR)
                {
                    tentativas++;
                    printf("Timeout - tentativa %d\n", tentativas);
                    continue;
                }

                if (tipo == NACK || tipo == ERRO)
                {
                    printf("Erro: arquivo não encontrado ou solicitação recusada.\n");
                    break;
                }

                if (tipo != tamanho_arquivo || tamanho != sizeof(tam_arquivo))
                {
                    printf("Resposta inválida do servidor.\n");
                    break;
                }

                memcpy(&tam_arquivo, buf, sizeof(tam_arquivo));

                sucesso = 1;
                break;
            }

            if (!sucesso)
            {
                fprintf(stderr, "Não foi possível obter o tamanho do arquivo.\n");
                continue;
            }

            printf("Tamanho do arquivo: %ld bytes\n", tam_arquivo);

            // Abre o arquivo antes de autorizar a transmissão
            FILE *arquivo = fopen(argumento, "wb");

            if (arquivo == NULL)
            {
                perror("Erro ao criar arquivo");
                envia_ethernet(meu_socket, buf, 0, sequencia, NACK);
                continue;
            }

            // Autoriza o servidor a iniciar a transmissão
            envia_ethernet(meu_socket, buf, 0, sequencia, OK);

            // ETAPA 2: Receber os dados do arquivo
            tentativas = 0;

            int finalizado = 0;
            int erro_transferencia = 0;
            long bytes_recebidos = 0;

            while (!finalizado && !erro_transferencia)
            {
                memset(buf, 0, sizeof(buf));

                recebido = recebe_ethernet(
                    meu_socket,
                    buf,
                    &tamanho,
                    &sequencia,
                    &tipo,
                    TIMEOUT);

                // Timeout: solicita retransmissão do pacote esperado
                if (recebido == ERROR)
                {
                    tentativas++;

                    if (tentativas >= TENTATIVAS)
                    {
                        fprintf(stderr, "Número de tentativas excedido.\n");
                        erro_transferencia = 1;
                        break;
                    }

                    printf("Timeout - tentativa %d\n", tentativas);

                    envia_ethernet(
                        meu_socket,
                        buf,
                        0,
                        sequencia,
                        NACK);

                    continue;
                }

                // Pacote de erro enviado pelo servidor
                if (tipo == ERRO || tipo == NACK)
                {
                    printf("Erro durante a transferência.\n");
                    erro_transferencia = 1;
                    break;
                }

                // Fim da transmissão
                if (tipo == fim_transmissao)
                {
                    finalizado = 1;
                    break;
                }

                // Recebimento de um bloco de dados
                if (tipo == dados_arquivo)
                {
                    if (tamanho > sizeof(buf))
                    {
                        printf("Pacote maior que o buffer disponível.\n");
                        erro_transferencia = 1;
                        break;
                    }

                    size_t gravados = fwrite(buf, 1, tamanho, arquivo);

                    if (gravados != tamanho)
                    {
                        perror("Erro ao gravar arquivo");
                        erro_transferencia = 1;
                        break;
                    }

                    bytes_recebidos += gravados;

                    envia_ethernet(
                        meu_socket,
                        buf,
                        0,
                        sequencia,
                        ACK);

                    // Reinicia o contador após receber um pacote corretamente
                    tentativas = 0;
                }
            }

            fclose(arquivo);

            if (finalizado && bytes_recebidos == tam_arquivo)
            {
                printf("Arquivo recebido com sucesso!\n");
            }
            else
            {
                fprintf(stderr,
                        "Transferência incompleta: %ld de %ld bytes recebidos.\n",
                        bytes_recebidos,
                        tam_arquivo);
            }

            tentativas = 0;
        }

        // else if (strcmp(comando, "put") == 0)
        // {
        //     if (argumento == NULL || strlen(argumento) == 0)
        //     {
        //         printf("Uso: put <arquivo>\n");
        //         continue;
        //     }
        //     memset(buf, 0, sizeof(buf));

        //     do
        //     {
        //         envia_ethernet(
        //             meu_socket,
        //             argumento,
        //             strlen(argumento) + 1,
        //             0,
        //             put);
        //         recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, TIMEOUT);

        //         if (tipo != OK)
        //         {
        //             printf("ERRO\n");
        //             continue;
        //         }

        //         if (tentativas >= TENTATIVAS)
        //         {
        //             fprintf(stderr, "ERRO AO EXECUTAR O COMANDO, NUMERO DE TENTATIVAS EXCEDIDO\n");

        //             exit(-1);
        //         }
        //         tentativas++;
        //     } while (recebido == ERROR);
        //     tam = retorna_tamanho(argumento);

        //     tentativas = 0;

        //     memcpy(buf, &tam, sizeof(tam));

        //     do
        //     {
        //         envia_ethernet(
        //             meu_socket,
        //             buf,
        //             sizeof(tam),
        //             sequencia,
        //             tamanho_arquivo);

        //         recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, 0);

        //         if (tipo == OK)
        //         {
        //             FILE *arquivo = fopen(argumento, "rb");

        //             if (arquivo == NULL)
        //             {
        //                 perror("Erro ao abrir arquivo");
        //                 envia_ethernet(meu_socket, buf, 0, sequencia, NACK);
        //                 break;
        //             }

        //             unsigned char buffer[117];
        //             unsigned char i = 0;
        //             size_t bytes_lidos;

        //             while ((bytes_lidos = fread(buffer, 1, sizeof(buffer), arquivo)) > 0)
        //             {
        //                 if (i >= 16)
        //                     i = 0;

        //                 // Envia dados ou não?
        //                 if (feof(arquivo))
        //                 {
        //                     envia_ethernet(meu_socket, buf, 0, 0, fim_transmissao);
        //                     // recebe_ethernet(meu_socket, dados, &tamanho, &sequencia, &tipo, 0);
        //                 }

        //                 envia_ethernet(meu_socket, buffer, sizeof(buffer), i, dados_arquivo);
        //                 recebido = recebe_ethernet(meu_socket, buf, &tamanho, &sequencia, &tipo, 0);
        //                 if (tipo == NACK)
        //                 {
        //                     fseek(arquivo, -bytes_lidos, SEEK_CUR);
        //                 }
        //                 else
        //                 {
        //                     i++;
        //                 }
        //             }
        //         }
        //         else
        //         {
        //             printf("ERRO\n");
        //         }
        //     } while (recebido == ERROR);
        // }

        else if (strcmp(comando, "put") == 0)
        {
            if (argumento == NULL || strlen(argumento) == 0)
            {
                printf("Uso: put <arquivo>\n");
                continue;
            }

            tentativas = 0;
            int sucesso = 1;

            long tam = retorna_tamanho(argumento);

            if (tam < 0)
            {
                printf("Não foi possível obter o tamanho do arquivo.\n");
                continue;
            }

            FILE *arquivo = fopen(argumento, "rb");

            if (arquivo == NULL)
            {
                perror("Erro ao abrir arquivo");
                continue;
            }

            memset(buf, 0, sizeof(buf));

            int autorizado = 0;

            while (tentativas < TENTATIVAS)
            {
                envia_ethernet(
                    meu_socket,
                    argumento,
                    strlen(argumento) + 1,
                    0,
                    put);

                recebido = recebe_ethernet(
                    meu_socket,
                    buf,
                    &tamanho,
                    &sequencia,
                    &tipo,
                    TIMEOUT);

                if (recebido == ERROR)
                {
                    tentativas++;
                    printf("Timeout - tentativa %d\n", tentativas);
                    continue;
                }

                if (tipo == OK)
                {
                    autorizado = 1;
                    break;
                }

                if (tipo == NACK || tipo == ERRO)
                {
                    printf("Servidor recusou a solicitação.\n");
                    sucesso = 0;
                    break;
                }
            }

            if (!autorizado)
            {
                if (sucesso)
                    printf("Número de tentativas excedido.\n");

                fclose(arquivo);
                continue;
            }

            tentativas = 0;
            int tamanho_aceito = 0;

            memcpy(buf, &tam, sizeof(tam));

            while (tentativas < TENTATIVAS)
            {
                envia_ethernet(
                    meu_socket,
                    buf,
                    sizeof(tam),
                    0,
                    tamanho_arquivo);

                recebido = recebe_ethernet(
                    meu_socket,
                    buf,
                    &tamanho,
                    &sequencia,
                    &tipo,
                    TIMEOUT);

                if (recebido == ERROR)
                {
                    tentativas++;
                    printf("Timeout - tentativa %d\n", tentativas);
                    continue;
                }

                if (tipo == OK)
                {
                    tamanho_aceito = 1;
                    break;
                }

                if (tipo == NACK || tipo == ERRO)
                {
                    printf("Servidor recusou o tamanho do arquivo.\n");
                    sucesso = 0;
                    break;
                }
            }

            if (!tamanho_aceito)
            {
                if (sucesso)
                    printf("Número de tentativas excedido.\n");

                fclose(arquivo);
                continue;
            }

            tentativas = 0;

            unsigned char buffer[117];
            unsigned char seq = 0;
            size_t bytes_lidos;

            while ((bytes_lidos = fread(buffer, 1, sizeof(buffer), arquivo)) > 0)
            {
                int confirmado = 0;
                tentativas = 0;

                while (tentativas < TENTATIVAS)
                {
                    envia_ethernet(
                        meu_socket,
                        buffer,
                        bytes_lidos,
                        seq,
                        dados_arquivo);

                    recebido = recebe_ethernet(
                        meu_socket,
                        buf,
                        &tamanho,
                        &sequencia,
                        &tipo,
                        TIMEOUT);

                    if (recebido == ERROR)
                    {
                        tentativas++;
                        printf("Timeout - tentativa %d (sequência %d)\n",
                               tentativas, seq);
                        continue;
                    }

                    if (tipo == ACK && sequencia == seq)
                    {
                        confirmado = 1;
                        break;
                    }

                    if (tipo == NACK)
                    {
                        tentativas++;
                        printf("NACK recebido - retransmitindo sequência %d\n", seq);
                        continue;
                    }

                    if (tipo == ERRO)
                    {
                        printf("Erro informado pelo servidor.\n");
                        sucesso = 0;
                        break;
                    }
                }

                if (!confirmado)
                {
                    if (sucesso)
                        printf("Número de tentativas excedido.\n");

                    sucesso = 0;
                    break;
                }

                seq = (seq + 1) % 16;
            }

            if (sucesso)
            {
                envia_ethernet(
                    meu_socket,
                    buf,
                    0,
                    seq,
                    fim_transmissao);

                printf("Arquivo enviado com sucesso!\n");
            }

            fclose(arquivo);
            tentativas = 0;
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
