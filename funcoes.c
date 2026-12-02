#include <stdio.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/socket.h>
#include "funcoes.h"
#include "pacote.h"

void print_dir_atual(char *buf)
{

    char *atual = getcwd(buf, sizeof(buf));
    printf("%s\n", atual);
}

char *func_CD(char *caminho, char *buf)
{

    if (chdir(caminho) == 0)
    {
        return (getcwd(buf, sizeof(buf)));
    }
    else
    {
        perror("Erro ao mudar de diretorio");
    }

    return (getcwd(buf, sizeof(buf)));
}

int func_LS(char *caminho)
{

    DIR *diretorio;
    struct dirent *entrada;

    diretorio = opendir(caminho);

    if (diretorio == NULL)
    {
        perror("Erro ao abrir diretorio");
        return -1;
    }

    while ((entrada = readdir(diretorio)) != NULL)
    {
        printf("%s\n", entrada->d_name);
    }

    closedir(diretorio);

    return 0;
}

int func_PUT(int socket, char *caminho)
{
    FILE *arquivo = fopen(caminho, "rb");

    if (arquivo == NULL)
    {
        perror("Erro ao abrir arquivo");
        return -1;
    }

    unsigned char buffer[117];
    size_t bytes_lidos;

    while ((bytes_lidos = fread(buffer, 1, sizeof(buffer), arquivo)) > 0)
    {

        // aqui deve ser montada e enviada as mensagens com os bytes lidos
    }

    fclose(arquivo);

    return 0;
}

int func_GET(int socket, char *nomeArquivo)
{
    FILE *arquivo = fopen(nomeArquivo, "wb");

    if (arquivo == NULL)
    {
        perror("Erro ao criar arquivo");
        return -1;
    }

    struct pacote p;

    while (1)
    {

        // Recebe pacote
        ssize_t recebido = recv(
            socket,
            &p,
            sizeof(p),
            0);

        if (recebido < 0)
        {
            perror("Erro ao receber mensagem");
            fclose(arquivo);
            return -1;
        }

        // Verifica o tipo da mensagem (tirar como comentario depois de tirar o campo tipo também)
        // unsigned char tipo = p.tipo;

        // if (tipo == fim_transmissao)
        //     break;

        // // Escreve o conteúdo do arquivo
        // size_t escritos = fwrite(
        //     msg.m->dados,
        //     1,
        //     msg.tamanho,
        //     arquivo);

        // if (escritos != msg.tamanho)
        // {
        //     perror("Erro ao escrever arquivo");
        //     fclose(arquivo);
        //     return -1;
        // }
    }

    fclose(arquivo);

    printf("Arquivo recebido com sucesso!\n");

    return 0;
}

int executa_lcd(char *caminho)
{
    if (caminho == NULL || strlen(caminho) == 0)
    {
        caminho = getenv("HOME");

        if (caminho == NULL)
        {
            fprintf(stderr, "Diretorio HOME nao encontrado\n");
            return -1;
        }
    }

    if (chdir(caminho) == -1)
    {
        perror("Erro ao mudar diretorio local");
        return -1;
    }

    return 0;
}

int executa_lls(void)
{
    DIR *diretorio;
    struct dirent *entrada;

    diretorio = opendir(".");

    if (diretorio == NULL)
    {
        perror("Erro ao abrir diretorio local");
        return -1;
    }

    while ((entrada = readdir(diretorio)) != NULL)
    {
        if (strcmp(entrada->d_name, ".") != 0 &&
            strcmp(entrada->d_name, "..") != 0)
        {
            printf("%s\n", entrada->d_name);
        }
    }

    closedir(diretorio);

    return 0;
}