
# Variáveis de Compilação
CC = gcc
CFLAGS = -Wall -Wextra

# Arquivos de biblioteca (Objetos)
LIBS_OBJ = pacote.o rede.o

# Alvos principais
all: servidor cliente

# Compilação do Servidor
# Ele depende do servidor.c e do objeto da biblioteca ethernet
server: server.c rede.o pacote.o funcoes.o
	$(CC) $(CFLAGS) server.c rede.o pacote.o funcoes.o -o server

# Compilação do Cliente
client: client.c rede.o pacote.o funcoes.o
	$(CC) $(CFLAGS) client.c rede.o pacote.o funcoes.o -o client

rede:
	$(CC) $(CFLAGS) -c rede.c -o rede.o

pacote:
	$(CC) $(CFLAGS) -c pacote.c -o pacote.o

funcoes:
	$(CC) $(CFLAGS) -c funcoes.c -o funcoes.o
# Limpeza dos arquivos temporários
clean:
	rm -f server client pacote.o rede.o funcoes.o

# Para rodar de forma prática (ajuste os nomes se necessário)
run-server:
	sudo ip netns exec ns1 ./server

run-client:
	sudo ip netns exec ns2 ./client