#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include "headers/globali.h"
#include "headers/client.h"

int fd_connessione;
bool flag_uscita;
pthread_mutex_t semaforo = PTHREAD_MUTEX_INITIALIZER;

int main() {
    struct sockaddr_in indirizzo_srv;
    char spazio_dati[BUFFER_SIZE] = {0};
    pthread_t thread_lettura;

    fd_connessione = apri_connessione_tcp(&indirizzo_srv);

    if (fd_connessione > 0) {
        flag_uscita = false;

        printf("Connesso al server. Digita comandi ('help' per info):\n");

        pthread_create(&thread_lettura, NULL, gestore_ricezione_irc, NULL);

        pthread_mutex_lock(&semaforo);
        while (!flag_uscita) {
            pthread_mutex_unlock(&semaforo);
            fgets(spazio_dati, BUFFER_SIZE - 2, stdin);

            if (strlen(spazio_dati) > 0) {
                if (strcmp(spazio_dati, "help\n") == 0) {
                    mostra_istruzioni();
                } else {
                    spazio_dati[strlen(spazio_dati) - 1] = '\r';
                    spazio_dati[strlen(spazio_dati)] = '\n';

                    send(fd_connessione, spazio_dati, strlen(spazio_dati), 0);

                    if (strncmp(spazio_dati, "quit", 4) == 0 || strcmp(spazio_dati, "server_off\r\n") == 0) {
                        printf("Chiusura in corso...\n");
                        pthread_mutex_lock(&semaforo);
                        flag_uscita = true;
                        pthread_mutex_lock(&semaforo); // Mantenuto il doppio lock originale
                    }
                }
            }
            memset(spazio_dati, 0, BUFFER_SIZE);
        }
        pthread_mutex_unlock(&semaforo);
        close(fd_connessione);
    }
    return 0;
}

void *gestore_ricezione_irc() {
    time_t momento;
    char *stringa_ora = NULL;
    char area_testo[BUFFER_SIZE] = {0};

    pthread_mutex_lock(&semaforo);
    while (!flag_uscita) {
        pthread_mutex_unlock(&semaforo);
        int letti = read(fd_connessione, area_testo, BUFFER_SIZE);

        if (letti > 0) {
            area_testo[letti - 2] = '\0';
            if (strcmp(area_testo, "quit") == 0) {
                printf("Chiusura in corso...\n");
                pthread_mutex_lock(&semaforo);
                flag_uscita = true;
                pthread_mutex_unlock(&semaforo);
            } else {
                esegui_analisi_risposta(area_testo);
            }

            momento = time(NULL);
            stringa_ora = ctime(&momento);
            stringa_ora[strlen(stringa_ora) - 1] = '\0';
            printf("%s: %s\n", stringa_ora, area_testo);
        }
    }
    pthread_mutex_unlock(&semaforo);
    return NULL;
}