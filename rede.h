#ifndef __REDE__
#define __REDE__

#define ERROR -1
#define NOERROR 0

// cria o raw socket, permitindo a comunicação entre dois computadores
int cria_raw_socket(char *nome_interface_rede);

/*
envia a mensagem m pelo soquete com o tamanho especificado,
retorna 0 se sucesso e -1 se erro
*/
int envia_mensagem(int soquete, unsigned char *origem,
    unsigned char *destino, unsigned short tamanho, unsigned char *sequencia,
    unsigned char *tipo, unsigned char *dados);

// recebe a mensagem no soquete s
int recebe_mensagem(int soquete, int timeoutMillis, unsigned char *buffer, int tamanho_buffer);

// Le e decodifica a mensagem
int le_mensagem(unsigned char *mensagem);

// fecha o soquete
int fechar_socket(int soquete);


#endif