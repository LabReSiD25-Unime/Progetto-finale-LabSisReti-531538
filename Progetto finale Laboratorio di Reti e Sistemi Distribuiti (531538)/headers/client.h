#ifndef CLIENT_H
#define CLIENT_H

#include <netinet/in.h>

// Funzioni implementate in client.c
void *gestore_ricezione_irc();

// Funzioni implementate in utils_client.c
int apri_connessione_tcp(struct sockaddr_in *struttura_indirizzo);
void mostra_istruzioni();
void esegui_analisi_risposta(char *msg);

#endif //CLIENT_H