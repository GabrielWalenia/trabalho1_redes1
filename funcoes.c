#include <stdio.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include "funcoes.h"
#include "rede.h"
#include "pacote.h"
#include <fcntl.h>

void mostrar_permissoes(mode_t modo)
{
    char permissoes[11];

    // Tipo do arquivo
    if (S_ISDIR(modo))
        permissoes[0] = 'd';
    else if (S_ISLNK(modo))
        permissoes[0] = 'l';
    else if (S_ISCHR(modo))
        permissoes[0] = 'c';
    else if (S_ISBLK(modo))
        permissoes[0] = 'b';
    else if (S_ISFIFO(modo))
        permissoes[0] = 'p';
    else if (S_ISSOCK(modo))
        permissoes[0] = 's';
    else
        permissoes[0] = '-';

    permissoes[1] = (modo & S_IRUSR) ? 'r' : '-';
    permissoes[2] = (modo & S_IWUSR) ? 'w' : '-';
    permissoes[3] = (modo & S_IXUSR) ? 'x' : '-';
    permissoes[4] = (modo & S_IRGRP) ? 'r' : '-';
    permissoes[5] = (modo & S_IWGRP) ? 'w' : '-';
    permissoes[6] = (modo & S_IXGRP) ? 'x' : '-';
    permissoes[7] = (modo & S_IROTH) ? 'r' : '-';
    permissoes[8] = (modo & S_IWOTH) ? 'w' : '-';
    permissoes[9] = (modo & S_IXOTH) ? 'x' : '-';
    permissoes[10] = '\0';

    printf("%s ", permissoes);
}

int func_LSF(const char *caminho, int flag_a, int flag_l)
{
    DIR *diretorio = opendir(caminho);

    if (diretorio == NULL)
    {
        perror("Erro ao abrir diretorio");
        return -1;
    }

    struct dirent *entrada;
    struct stat info;

    while ((entrada = readdir(diretorio)) != NULL)
    {

        // Ignora arquivos ocultos, exceto se -a estiver ativo
        if (!flag_a && entrada->d_name[0] == '.')
            continue;

        // Sem a flag -l
        if (!flag_l)
        {
            printf("%s\n", entrada->d_name);
            continue;
        }

        // Obtém informações do arquivo
        if (fstatat(dirfd(diretorio), entrada->d_name,
                    &info, AT_SYMLINK_NOFOLLOW) == -1)
        {
            perror("Erro ao obter informacoes");
            continue;
        }

        // Permissões
        mostrar_permissoes(info.st_mode);

        // Número de links
        printf("%2lu ", (unsigned long)info.st_nlink);

        // Proprietário
        struct passwd *usuario = getpwuid(info.st_uid);

        if (usuario != NULL)
            printf("%-8s ", usuario->pw_name);
        else
            printf("%-8u ", (unsigned int)info.st_uid);

        // Grupo
        struct group *grupo = getgrgid(info.st_gid);

        if (grupo != NULL)
            printf("%-8s ", grupo->gr_name);
        else
            printf("%-8u ", (unsigned int)info.st_gid);

        // Tamanho
        printf("%8lld ", (long long)info.st_size);

        // Data de modificação
        struct tm data;

        if (localtime_r(&info.st_mtime, &data) != NULL)
        {
            char data_formatada[32];

            strftime(data_formatada, sizeof(data_formatada),
                     "%b %d %H:%M", &data);

            printf("%s ", data_formatada);
        }

        // Nome
        printf("%s\n", entrada->d_name);
    }

    closedir(diretorio);

    return 0;
}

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