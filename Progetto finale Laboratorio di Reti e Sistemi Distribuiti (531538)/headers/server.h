#ifndef SERVER_H
#define SERVER_H

#include <netinet/in.h>
#include <sys/select.h>
#include "globali.h"

#define MAX_NUM 10 // massimo numero di thread/slot attivi
#define MAX_SOCKET 1020

typedef struct {
    int sockfd;
    char buffer[BUFFER_SIZE];
} message;

// Funzioni implementate in utils_server.c
int prepara_socket_ascolto(struct sockaddr_in *indirizzo, int coda, unsigned int porta);
void configura_non_bloccante(int fd);
void invia_risposta_client(int fd, char testo[]);
void prepara_set_fd(fd_set *set, int vett_fd[], int n);
int gestisci_nuovo_utente(int *vett_fd, int *quantita, struct sockaddr_in *ind_c, socklen_t *lungh);
void rimuovi_singolo_client(int *vett_fd, int *quantita, int *pos);
void chiudi_tutte_connessioni(int *vett_fd, int n);

// Funzioni implementate in servizi.c
void azione_nick(int fd, char* nome_scelto);
void azione_join(int fd, char* elenco_stanze);
void azione_part(int fd, char* elenco_stanze);
void azione_topic(int fd, char* parametri);
void azione_quit(int fd);
void azione_privmsg(int fd, char* destinatari, char* corpo_testo);

#endif //SERVER_H