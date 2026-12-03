#include <stdio.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include "funcoes.h"
#include "rede.h"
#include "pacote.h"

int print_dir_atual(char *dir, int tamanho)
{

    if (dir == NULL || tamanho == 0)
        return ERROR;

    if (getcwd(dir, tamanho) == NULL)
    {
        perror("Erro ao obter diretorio atual\n");
        return ERROR;
    }

    return NOERROR;
}

char *func_CD(char *caminho, char *buf, size_t tamanho)
{
    if (caminho == NULL || buf == NULL)
        return NULL;

    if (chdir(caminho) == 0)
    {
        return (getcwd(buf, tamanho));
    }
    else
    {
        perror("Erro ao mudar de diretorio");
        return NULL;
    }
}

// int func_LS(const char *caminho, char *buf, size_t tamanho)
// {

//     DIR *diretorio;
//     struct dirent *entrada;
//     size_t usado = 0;

//     if (caminho == NULL || buf == NULL || tamanho == 0)
//         return ERROR;

//     buf[0] = '\0';

//     diretorio = opendir(caminho);

//     if (diretorio == NULL)
//     {
//         perror("Erro ao abrir diretorio");
//         return ERROR;
//     }
//     while ((entrada = readdir(diretorio)) != NULL)
//     {
//         int escrito = snprintf(
//             buf + usado,
//             tamanho - usado,
//             "%s\n",
//             entrada->d_name);

//         if (escrito < 0 || escrito >= tamanho - usado)
//         {
//             fprintf(stderr, "Listagem excedeu o tamanho do buffer\n");
//             closedir(diretorio);
//             return ERROR;
//         }

//         usado += escrito;
//     }

//     closedir(diretorio);

//     return NOERROR;
// }

// int func_PUT(int socket, char *caminho)
// {
//     FILE *arquivo = fopen(caminho, "rb");

//     if (arquivo == NULL)
//     {
//         perror("Erro ao abrir arquivo");
//         return -1;
//     }

//     unsigned char buffer[117];
//     size_t bytes_lidos;

//     while ((bytes_lidos = fread(buffer, 1, sizeof(buffer), arquivo)) > 0)
//     {

//         // aqui deve ser montada e enviada as mensagens com os bytes lidos
//     }

//     fclose(arquivo);

//     return 0;
// }

long retorna_tamanho(char *nomeArquivo)
{
    if (!nomeArquivo)
    {
        return -1;
    }

    struct stat status;

    stat(nomeArquivo, &status);

    return status.st_size;
}

// int func_GET(int socket, char *nomeArquivo)
// {
//     FILE *arquivo = fopen(nomeArquivo, "wb");

//     if (arquivo == NULL)
//     {
//         perror("Erro ao criar arquivo");
//         return -1;
//     }

//     struct pacote p;

//     // fseek(arquivo, 0, SEEK_SET);
//     // while (!feof(documento))
//     // {
//     //     bytes = fread(buffer, 1, BUFFER_SIZE, documento);
//     //     fwrite(buffer, 1, bytes, biblioteca);
//     // }

//     while (1)
//     {

//         // Recebe pacote
//         ssize_t recebido = recv(
//             socket,
//             &p,
//             sizeof(p),
//             0);

//         if (recebido < 0)
//         {
//             perror("Erro ao receber mensagem");
//             fclose(arquivo);
//             return -1;
//         }

//         // Verifica o tipo da mensagem (tirar como comentario depois de tirar o campo tipo também)
//         // unsigned char tipo = p.tipo;

//         // if (tipo == fim_transmissao)
//         //     break;

//         // // Escreve o conteúdo do arquivo
//         // size_t escritos = fwrite(
//         //     msg.m->dados,
//         //     1,
//         //     msg.tamanho,
//         //     arquivo);

//         // if (escritos != msg.tamanho)
//         // {
//         //     perror("Erro ao escrever arquivo");
//         //     fclose(arquivo);
//         //     return -1;
//         // }
//     }

//     fclose(arquivo);

//     printf("Arquivo recebido com sucesso!\n");

//     return 0;
// }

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