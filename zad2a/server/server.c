#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include <inttypes.h>
#include <netinet/in.h>
#include <arpa/inet.h>


#define READ_BUF_SIZE 100000
#define SEND_BUF_SIZE 18
#define DEFAULT_PORT 5000

// Funkcje pomocniczne do odczytywania i wpisywania wartości do nagłówka bufora
uint32_t get_u32(char* buf){
    const unsigned char *b = (const unsigned char *)buf;
    return (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | (uint32_t)b[3];
}

uint64_t get_u64(char* buf){
    return (uint64_t)get_u32(buf) << 32 | (uint64_t)get_u32(buf + 4);
}

void put_u32(char* buf, uint32_t value){
    buf[0] = value >> 24;
    buf[1] = value >> 16;
    buf[2] = value >> 8;
    buf[3] = value;
}

void put_u64(char* buf, uint64_t value){
    put_u32(buf, (uint32_t)(value >> 32));
    put_u32(buf + 4, (uint32_t)value);
}

int main(int argc, char *argv[]){
    int                         sfd, port, length;
    char                        rbuf[READ_BUF_SIZE];
    char                        sbuf[SEND_BUF_SIZE];
    ssize_t                     nread;
    struct sockaddr_in          server;
    struct sockaddr_storage     peer_addr;
    socklen_t                   peer_addrlen;
    uint32_t                    sequence;
    uint64_t                    timestamp;
    uint32_t                    declared_size;

    setvbuf(stdout, NULL, _IOLBF, 0);   /* logi widoczne od razu w docker logs */

    if ((sfd=socket(AF_INET, SOCK_DGRAM, 0)) < 0){
        perror("socket()");
        exit(1);
    }

    int opt = 1;
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // zwiększenie bufora odbiorczego
    int rcvbuf = 4 * 1024 * 1024;
    setsockopt(sfd, SOL_SOCKET, SO_RCVBUF, &rcvbuf, sizeof(rcvbuf));


    memset(&server, 0, sizeof(server));

    port = (argc > 1) ? atoi(argv[1]) : DEFAULT_PORT;
    if (port <= 0){
        port = DEFAULT_PORT;
    }
    server.sin_family      = AF_INET;
    server.sin_port        = htons(port);
    server.sin_addr.s_addr = INADDR_ANY;

    if ((bind(sfd, (struct sockaddr *)&server, sizeof(server))) < 0){
        perror("bind()");
        exit(1);
    }
    printf("bind() successful\n");

    length = sizeof(server);
    if (getsockname(sfd,(struct sockaddr *) &server, &length) == -1) {
        perror("getting socket name");
        exit(1);
    }
    printf("Socket port #%d\n", ntohs(server.sin_port));


    printf("waiting for packets...\n");    

    for (;;) {
        peer_addrlen = sizeof(peer_addr);
        nread = recvfrom(sfd, rbuf, READ_BUF_SIZE, 0, (struct sockaddr *) &peer_addr, &peer_addrlen);

        if(nread < 0){
            perror("recvfrom()");
            continue;
        }
        
        if(nread < 16){
            fprintf(stderr, "datagram too small (minimum 16B, header size)");
            continue;
        }

        sequence = get_u32(&rbuf[0]);
        timestamp = get_u64(&rbuf[4]);
        declared_size = get_u32(&rbuf[12]);
        

        if(declared_size != (uint32_t)nread){
            printf("seq=%" PRIu32 "\t deklarowany rozmiar jest niezgodny z rozmiarem otrzymanego datagramu\ndeclared=%" PRIu32 "\nnread=%zd\n", sequence, declared_size, nread);
            continue;
        }

        sbuf[0] = 'O';
        sbuf[1] = 'K';
        put_u32(&sbuf[2], sequence);
        put_u64(&sbuf[6], timestamp);
        put_u32(&sbuf[14], (uint32_t)nread);

        if(sendto(sfd, sbuf, sizeof(sbuf), 0, (struct sockaddr *)&peer_addr, peer_addrlen) < 0){
            perror("sendto()");
        }else{
            printf("seq=%" PRIu32 ": OK read=%zdB od %s:%d\n", sequence, nread, inet_ntoa(((struct sockaddr_in *)&peer_addr)->sin_addr), ntohs(((struct sockaddr_in *)&peer_addr)->sin_port));
        }

    }

    close(sfd);
}
