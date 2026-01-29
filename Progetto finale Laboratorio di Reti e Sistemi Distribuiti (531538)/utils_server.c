#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include "headers/globali.h"

int prepara_socket_ascolto(struct sockaddr_in *indirizzo, int coda, unsigned int porta) {
    int s_fd;
    if ((s_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Errore creazione socket");
        exit(EXIT_FAILURE);
    }
    indirizzo->sin_family = AF_INET;
    indirizzo->sin_addr.s_addr = INADDR_ANY;
    indirizzo->sin_port = htons(porta);
    
    if (bind(s_fd, (struct sockaddr *)indirizzo, sizeof(*indirizzo)) < 0) {
        perror("Errore bind");
        exit(EXIT_FAILURE);
    }
    if (listen(s_fd, coda) < 0) {
        perror("Errore listen");
        exit(EXIT_FAILURE);
    }
    return s_fd;
}

void invia_risposta_client(int fd, char testo[]) {
    char temp_buf[BUFFER_SIZE];
    printf("Output -> %s\n", testo);
    sprintf(temp_buf, "%s\r\n", testo);
    write(fd, temp_buf, strlen(temp_buf));
}

void configura_non_bloccante(int fd) {
    int stato = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, stato | O_NONBLOCK);
}

void prepara_set_fd(fd_set *set, int vett_fd[], int n) {
    FD_ZERO(set);
    for (int i = 0; i < n; i++) {
        FD_SET(vett_fd[i], set);
    }
}

int gestisci_nuovo_utente(int *vett_fd, int *quantita, struct sockaddr_in *ind_c, socklen_t *lungh) {
    int accettato = accept(vett_fd[0], (struct sockaddr *)ind_c, lungh);
    if (accettato < 0) {
        perror("Errore accept\n");
    } else {
        printf("Nuovo utente, socket: %d.\n", accettato);
        configura_non_bloccante(accettato);
        vett_fd[*quantita] = accettato;
        *quantita = *quantita + 1;
    }
    return accettato;
}

void rimuovi_singolo_client(int *vett_fd, int *quantita, int *pos) {
    int k = *pos;
    close(vett_fd[*pos]);
    printf("Chiuso socket: %d\n", vett_fd[*pos]);

    while (k < *quantita) {
        vett_fd[k] = vett_fd[k + 1];
        k++;
    }

    *pos = *pos - 1;
    *quantita = *quantita - 1;
}

void chiudi_tutte_connessioni(int *vett_fd, int n) {
    for (int i = 1; i < n; i++) {
        close(vett_fd[i]);
    }
}