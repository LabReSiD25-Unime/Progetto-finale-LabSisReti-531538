#include <stdio.h>
#include <unistd.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "headers/globali.h"
#include "headers/server.h"

pthread_cond_t condizione_thread = PTHREAD_COND_INITIALIZER;
pthread_mutex_t blocco_globale = PTHREAD_MUTEX_INITIALIZER;
int processi_attivi; // conta i thread in funzione

void *elaborazione_comando_irc(void *argomento) {
    message *mess = (message *)argomento;
    char *parametri_extra = strchr(mess->buffer, ' ');

    printf("Socket %d riceve: %s\n", mess->sockfd, mess->buffer);
    if (parametri_extra != NULL) {
        parametri_extra[0] = '\0';
        parametri_extra++;
        if (parametri_extra[strlen(parametri_extra) - 2] == '\r' && parametri_extra[strlen(parametri_extra) - 1] == '\n') {
            parametri_extra[strlen(parametri_extra) - 2] = '\0';
            if (!strcmp(mess->buffer, "nick"))
                azione_nick(mess->sockfd, parametri_extra);
            else if (!strcmp(mess->buffer, "join"))
                azione_join(mess->sockfd, parametri_extra);
            else if (!strcmp(mess->buffer, "part"))
                azione_part(mess->sockfd, parametri_extra);
            else if (!strcmp(mess->buffer, "topic"))
                azione_topic(mess->sockfd, parametri_extra);
            else if (!strcmp(mess->buffer, "quit"))
                azione_quit(mess->sockfd);
            else {
                azione_privmsg(mess->sockfd, mess->buffer, parametri_extra);
            }
        } else {
            invia_risposta_client(mess->sockfd, "421 Comando sconosciuto");
        }
    } else {
        if (!strncmp(mess->buffer, "quit", 4))
            azione_quit(mess->sockfd);
        else
            invia_risposta_client(mess->sockfd, "421 Comando sconosciuto");
    }
    free(mess);

    pthread_mutex_lock(&blocco_globale);
    processi_attivi--;
    pthread_cond_signal(&condizione_thread);
    pthread_mutex_unlock(&blocco_globale);

    return NULL;
}

int main() {
    int elenco_socket[MAX_SOCKET]; 
    int num_elementi = 0, socket_piu_alto = 0;
    struct sockaddr_in info_srv, info_cli;
    socklen_t lungh_cli = sizeof(info_cli);
    pthread_t id_thread;
    fd_set set_monitoraggio;
    struct timeval attesa_select;
    bool arresto_sistema = false;

    elenco_socket[0] = prepara_socket_ascolto(&info_srv, MAX_NUM, PORT);
    num_elementi++;
    socket_piu_alto = elenco_socket[0];

    configura_non_bloccante(elenco_socket[0]);

    printf("Server avviato sulla porta %d...\n", PORT);
    while (!arresto_sistema) {
        prepara_set_fd(&set_monitoraggio, elenco_socket, num_elementi);
        attesa_select.tv_sec = 15;
        attesa_select.tv_usec = 0;
        
        int fds_pronti = select(socket_piu_alto + 1, &set_monitoraggio, NULL, NULL, &attesa_select);
        if (fds_pronti == -1) {
            perror("Errore select");
            exit(EXIT_FAILURE);
        } else {
            // NUOVA CONNESSIONE
            if (FD_ISSET(elenco_socket[0], &set_monitoraggio) && num_elementi < MAX_SOCKET) {
                int nuovo_fd = gestisci_nuovo_utente(elenco_socket, &num_elementi, &info_cli, &lungh_cli);
                if (nuovo_fd > socket_piu_alto)
                    socket_piu_alto = nuovo_fd;
            }
            // LETTURA DATI
            if (num_elementi > 1) {
                int idx = 1, contatore_letti = 0;
                while (idx < num_elementi && contatore_letti < fds_pronti && !arresto_sistema) {
                    if (FD_ISSET(elenco_socket[idx], &set_monitoraggio)) {
                        message *msg_ptr = malloc(sizeof(message));

                        int byte_ricevuti = read(elenco_socket[idx], msg_ptr->buffer, BUFFER_SIZE - 1);
                        if (byte_ricevuti > 0) {
                            msg_ptr->buffer[byte_ricevuti] = '\0';
                            if ((strcmp(msg_ptr->buffer, "server_off\r\n") == 0)) {
                                chiudi_tutte_connessioni(elenco_socket, num_elementi);
                                arresto_sistema = true;
                                free(msg_ptr);
                            } else {
                                msg_ptr->sockfd = elenco_socket[idx];
                                pthread_mutex_lock(&blocco_globale);
                                processi_attivi++;
                                while (processi_attivi >= MAX_NUM) {
                                    pthread_cond_wait(&condizione_thread, &blocco_globale);
                                }
                                pthread_mutex_unlock(&blocco_globale);

                                if (!strncmp(msg_ptr->buffer, "quit", 4))
                                    rimuovi_singolo_client(elenco_socket, &num_elementi, &idx);
                                
                                pthread_create(&id_thread, NULL, elaborazione_comando_irc, msg_ptr);
                            }
                        }
                        contatore_letti++;
                    }
                    idx++;
                }
            }
        }
    }

    pthread_mutex_lock(&blocco_globale);
    while (processi_attivi > 0) {
        pthread_cond_wait(&condizione_thread, &blocco_globale);
    }
    pthread_mutex_unlock(&blocco_globale);

    close(elenco_socket[0]);
    printf("Server fermato.\n");
    return 0;
}