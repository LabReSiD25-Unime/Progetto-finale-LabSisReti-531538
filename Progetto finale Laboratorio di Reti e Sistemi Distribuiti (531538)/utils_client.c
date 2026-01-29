#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "headers/globali.h"

#define IP_DESTINAZIONE "127.0.0.1"

int apri_connessione_tcp(struct sockaddr_in *struttura_indirizzo) {
    int descrittore;
    if ((descrittore = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Errore socket");
        exit(EXIT_FAILURE);
    }

    struttura_indirizzo->sin_family = AF_INET;
    struttura_indirizzo->sin_port = htons(PORT);
    if (inet_pton(AF_INET, IP_DESTINAZIONE, &struttura_indirizzo->sin_addr) <= 0) {
        perror("IP non corretto");
        exit(EXIT_FAILURE);
    }

    if (connect(descrittore, (struct sockaddr *)struttura_indirizzo, sizeof(*struttura_indirizzo)) < 0) {
        perror("Errore connect");
        exit(EXIT_FAILURE);
    }
    return descrittore;
}

void mostra_istruzioni() {
    printf("Comandi disponibili (opzionali tra parentesi):\n");
    printf("Nome utente: nick <nickname>\n");
    printf("Entra nei canali: join <#chan1>{,<#chan2>} \n");
    printf("Messaggi: <dest>{,<dest>} <:testo>\n\t<dest> = <#channel> o <nickname>\n");
    printf("Argomento: topic <#channel> [:<topic>]\n");
    printf("Esci: part <#chan1>{,<#chan2>}\n");
    printf("Chiudi: quit [:<messaggio>]\n");
}

void esegui_analisi_risposta(char *msg) {
    // Funzione vuota come nell'originale
}