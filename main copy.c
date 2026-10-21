#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <net/ethernet.h>
#include <linux/if_packet.h>
#include <net/if.h>
#include <stdlib.h>
#include <sys/time.h>
#include <stdint.h>
#include <netinet/ip.h>
#include <unistd.h>
#include <string.h>
#define ETHSIZE 14
#define IPHSIZE 20
#define TCPHSIZE 20

typedef unsigned char BYTE;    // 8 bits
typedef unsigned short BYTEx2; // 16 bits
typedef unsigned long BYTEx4;

// How to use sockets?

//     Set up a socket.
//     Send and Receive the packets.
//     Close the socket.

// Typical Client Program Using TCP

//     Set up a Socket (Prepare to communicate)
//         Create a socket
//         Determine server IP address and port number
//         Initiate the connection to the server
//     Send and receive packets (Exchange data with the server)
//         Write data (i.e., request) to the socket
//         Read data (i.e., response) from the socket
//         Do stuff with the data (e.g., display a Web page)
//     Close the socket.

// Typical Server Program Using TCP

//     Set up a Socket (Prepare to communicate)
//         Create a socket s_listen (i.e., the listening socket)
//         Associate server’s IP address and port no. with the socket
//     Wait to hear from a client
//         Indicate how many connections can be pending on the socket
//         Accept an incoming connection from a client, create a new socket s_new for the client.
//     Send and receive packets (Exchange data with the client over the new socket s_new)
//         Read data (i.e., client request) from the socket
//         Handle the request
//         Write data (i.e., server response) to the socket
//         Close the socket s_new
//     Repeat 2.2-3.4 with the next connection request

int cria_raw_socket(char *nome_interface_rede)
{
  int soquete = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
  if (soquete == -1)
  {
    fprintf(stderr, "Erro ao criar socket: Verifique se você é root!\n");
    exit(-1);
  }
  int ifindex = if_nametoindex(nome_interface_rede);

  struct sockaddr_ll endereco = {0};
  endereco.sll_family = AF_PACKET;
  endereco.sll_protocol = htons(ETH_P_ALL);
  endereco.sll_ifindex = ifindex;

  // inicializa socket
  if (bind(soquete, (struct sockaddr *)&endereco, sizeof(endereco)) == -1)
  {
    fprintf(stderr, "Erro ao fazer bind no socket\n");
    exit(-1);
  }
  struct packet_mreq mr = {0};
  mr.mr_ifindex = ifindex;
  mr.mr_type = PACKET_MR_PROMISC;
  // Não joga fora o que identifica como lixo
  if (setsockopt(soquete, SOL_PACKET, PACKET_ADD_MEMBERSHIP, &mr, sizeof(mr)) == -1)
  {
    fprintf(stderr, "Erro ao fazer setsockopt: Verifique se a interface de rede foi especificada corretamente.\n");
    exit(-1);
  }
  const int timeoutMilis = 300;
  struct timeval timeout = {.tv_sec = timeoutMilis / 1000, .tv_usec = (timeoutMilis % 1000) * 1000};
  setsockopt(soquete, SOL_SOCKET, SO_RCVBUF, (char *)&timeout, sizeof(timeout));

  return soquete;
}

long long timestamp()
{
  struct timeval tp;
  gettimeofday(&tp, NULL);
  return tp.tv_sec * 1000 + tp.tv_usec / 1000;
}

int protocolo_e_valido(char *buffer, int tamanho_buffer)
{
  if (tamanho_buffer <= 0)
  {
    return 0;
  }
  // insira a sua validação de protocolo aqui
  return buffer[0] == 0x7f;
}
// retorna -1 se deu timeout, ou quantidade de bytes lidos
int recebe_mensagem(int soquete, int timeoutMillis, char *buffer, int tamanho_buffer)
{
  long long comeco = timestamp();
  struct timeval timeout = {.tv_sec = timeoutMillis / 1000, .tv_usec = (timeoutMillis % 1000) * 1000};
  setsockopt(soquete, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout));
  int bytes_lidos;
  do
  {
    bytes_lidos = recv(soquete, buffer, tamanho_buffer, 0);
    if (protocolo_e_valido(buffer, bytes_lidos))
    {
      return bytes_lidos;
    }
  } while (timestamp() - comeco <= timeoutMillis);
  return 0;
}
unsigned short in_cksum(uint16_t *ptr, int nbytes)
{
  register long sum = 0;
  uint16_t oddbyte;
  register uint16_t answer;
  while (nbytes > 1)
  {
    sum += *ptr++;
    nbytes -= 2;
  }
  if (nbytes == 1)
  {
    oddbyte = 0;
    *((unsigned char *)&oddbyte) = *(unsigned char *)ptr;
    sum += oddbyte;
  }
  sum = (sum >> 16) + (sum & 0xffff);
  sum += (sum >> 16);
  answer = ~sum;
  return answer;
}
// Decisão (faremos o comando digitado por argv ou scanf?)
//          Faremos um arquivo para o cliente e um para o servidor,
//          ou fazemos tudo no mesmo arquivo?
int main(int argc, char **argv)
{
  // Mensagem do protocolo
  BYTE ospf[56] = {0x02, 0x01, 0x00, 0x2c, 0xc0, 0xa8};
  BYTE l2[14] = {0x01, 0x00, 0x5e, 0x00, 0x00, 0x05, 0xc0, 0x01, 0x0f, 0x78, 0x00, 0x00, 0x08, 0x00};

  struct iphdr ip;
  memset(&ip, 0x0, IPHSIZE);
  ip.version = 4;
  ip.ihl = IPHSIZE >> 2;
  ip.tos = 0;
  ip.tot_len = htons(56 + IPHSIZE);
  ip.id = htons(rand() % 65535);
  ip.frag_off = 0;
  ip.ttl = htons(254);
  ip.protocol = 0x59;
  ip.saddr = inet_addr(argv[2]);
  ip.daddr = inet_addr("255.0.0.5");
  ip.check = (unsigned short)in_cksum((unsigned short *)&ip, IPHSIZE);

  BYTE buf[300];
  memcpy(buf, l2, ETHSIZE);
  memcpy(buf + ETHSIZE, &ip, IPHSIZE);
  memcpy(buf + ETHSIZE + IPHSIZE, ospf, 56);

  int sock_fd = cria_raw_socket(argv[1]);
  if (!(sock_fd))
  {
    printf("falha ao criar socket");
    return -1;
  }
  write(sock_fd, (BYTE *)buf, ETHSIZE + ntohs(ip.tot_len));

  return 0;
}
