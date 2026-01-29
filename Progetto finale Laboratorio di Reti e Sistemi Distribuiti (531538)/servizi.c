#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>
#include "headers/servizi.h"
#include <sys/socket.h>
#include "headers/globali.h"

users gruppo_utenti = {0};
channels gruppo_canali = {0};
pthread_mutex_t lock_dati = PTHREAD_MUTEX_INITIALIZER;

void azione_nick(int fd, char* nome_scelto) {
    char risp[BUFFER_SIZE - 2] = {0};
    if (strlen(nome_scelto) > 0) {
        if (strlen(nome_scelto) >= SIZE_NICKNAME)
            nome_scelto[SIZE_NICKNAME - 1] = '\0';

        if (controlla_valido(nome_scelto) && nome_scelto[0] != '#') {
            pthread_mutex_lock(&lock_dati);

            user *u_ref = trova_utente_da_fd(fd);
            if (u_ref != NULL) {
                if (trova_utente_da_nick(nome_scelto) != NULL) {
                    if (!strcmp(u_ref->nickname, nome_scelto))
                        sprintf(risp, "433 %s :Nickname già in uso", nome_scelto);
                    else
                        sprintf(risp, "436 %s :Collisione di nickname", nome_scelto);

                    invia_risposta_client(fd, risp);
                } else
                    strcpy(u_ref->nickname, nome_scelto);
            } else {
                if (gruppo_utenti.size == 0) {
                    gruppo_utenti.array = malloc(sizeof(user));
                    gruppo_utenti.size++;
                } else {
                    gruppo_utenti.size++;
                    gruppo_utenti.array = realloc(gruppo_utenti.array, gruppo_utenti.size * sizeof(user));
                }
                u_ref = &gruppo_utenti.array[gruppo_utenti.size - 1];
                u_ref->sockfd = fd;
                strcpy(u_ref->nickname, nome_scelto);
                printf("Registrato: %s\n", u_ref->nickname);
            }
            pthread_mutex_unlock(&lock_dati);
        } else {
            sprintf(risp, "432 %s :Nickname non valido", nome_scelto);
            invia_risposta_client(fd, risp);
        }
    } else
        invia_risposta_client(fd, "432 nick :Nickname non dato");
}

void azione_join(int fd, char* elenco_stanze) {
    bool completato = false;
    user *u_corr = NULL;

    pthread_mutex_lock(&lock_dati);

    u_corr = trova_utente_da_fd(fd);
    if (u_corr != NULL) {
        do {
            char risp_j[BUFFER_SIZE - 2] = {0};
            char *stanza_attuale = elenco_stanze;
            char *virgola_pos = strchr(elenco_stanze, ',');

            if (virgola_pos == NULL) {
                completato = true;
            } else {
                *virgola_pos = '\0';
                elenco_stanze = virgola_pos + 1;
            }
            if (strlen(stanza_attuale) > 1) {
                if (strlen(stanza_attuale) >= SIZE_CHANNEL_NAME)
                    stanza_attuale[SIZE_CHANNEL_NAME - 1] = '\0';
                if (stanza_attuale[0] == '#') {
                    stanza_attuale++;
                    if (controlla_valido(stanza_attuale)) {
                        channel *ch_ref = trova_canale_da_nome(stanza_attuale);
                        if (ch_ref != NULL) {
                            inserisci_in_canale(ch_ref, u_corr, fd);
                        } else {
                            gruppo_canali.size++;
                            if (gruppo_canali.size == 1) {
                                gruppo_canali.array = malloc(sizeof(channel));
                            } else {
                                gruppo_canali.array = realloc(gruppo_canali.array, gruppo_canali.size * sizeof(channel));
                            }
                            channel *nuova_s = &gruppo_canali.array[gruppo_canali.size - 1];
                            strcpy(nuova_s->name, stanza_attuale);
                            nuova_s->fd_operator = u_corr->sockfd;
                            nuova_s->topic[0] = '\0';
                            nuova_s->n_members = 0;
                            nuova_s->fd_members = NULL;
                            printf("Nuova stanza #%s creata\n", stanza_attuale);

                            inserisci_in_canale(nuova_s, u_corr, fd);
                        }
                    } else {
                        sprintf(risp_j, "403 #%s :Nome canale non valido", stanza_attuale);
                        invia_risposta_client(fd, risp_j);
                    }
                } else {
                    sprintf(risp_j, "403 %s :Nome canale non valido", stanza_attuale);
                    invia_risposta_client(fd, risp_j);
                }
            } else {
                sprintf(risp_j, "403 %s :Nome canale non valido", stanza_attuale);
                invia_risposta_client(fd, risp_j);
            }
        } while (!completato);
    } else {
        invia_risposta_client(fd, "451 :Registrati tramite nick prima");
    }
    pthread_mutex_unlock(&lock_dati);
}

void azione_part(int fd, char* elenco_stanze) {
    char mess_uscita[BUFFER_SIZE - 2] = {0};

    if (strlen(elenco_stanze) > 1) {
        if (controlla_valido(elenco_stanze)) {
            do {
                bool rimosso = false;
                char nome_s[SIZE_CHANNEL_NAME] = {0};

                elenco_stanze = estrai_nome_stanza(nome_s, elenco_stanze);
                if (strlen(nome_s) > 0 && controlla_valido(nome_s)) {
                    pthread_mutex_lock(&lock_dati);

                    channel *ch_ptr = trova_canale_da_nome(nome_s);
                    if (ch_ptr != NULL) {
                        if (rimuovi_da_canale(fd, ch_ptr))
                            rimosso = true;
                        else
                            sprintf(mess_uscita, "442 #%s :Non fai parte del canale", nome_s);
                    } else
                        sprintf(mess_uscita, "403 #%s :Canale insesistente", nome_s);

                    pthread_mutex_unlock(&lock_dati);
                } else
                    sprintf(mess_uscita, "403 #%s :Canale non valido", elenco_stanze);

                if (!rimosso)
                    invia_risposta_client(fd, mess_uscita);
            } while (elenco_stanze != NULL);
        } else {
            sprintf(mess_uscita, "403 %s :Canali non validi", elenco_stanze);
            invia_risposta_client(fd, mess_uscita);
        }
    } else
        invia_risposta_client(fd, "461 part :Servono più parametri");
}

void azione_topic(int fd, char* parametri) {
    char risp_t[BUFFER_SIZE - 2];

    if (strlen(parametri) > 0) {
        char *id_stanza = parametri;
        char *nuovo_topico = strchr(parametri, ' ');
        if (nuovo_topico != NULL) {
            nuovo_topico[0] = '\0';
            nuovo_topico++;
        }
        if (id_stanza[0] == '#' && controlla_valido(id_stanza) && strlen(id_stanza) > 1) {
            pthread_mutex_lock(&lock_dati);

            channel *ch_f = trova_canale_da_nome(++id_stanza);
            if (ch_f != NULL) {
                if (nuovo_topico == NULL) {
                    if (controlla_membro(ch_f, fd)) {
                        if (strlen(ch_f->topic) > 0)
                            sprintf(risp_t, "332 #%s :%s", ch_f->name, ch_f->topic);
                        else
                            sprintf(risp_t, "331 #%s :Nessun argomento presente", ch_f->name);
                    } else {
                        sprintf(risp_t, "442 #%s :Non sei membro", ch_f->name);
                    }
                } else {
                    if (controlla_finale(nuovo_topico)) {
                        nuovo_topico++;
                        if (ch_f->fd_operator == fd) {
                            if (strlen(nuovo_topico) >= SIZE_TOPIC)
                                nuovo_topico[SIZE_TOPIC - 1] = '\0';
                            strcpy(ch_f->topic, nuovo_topico);
                            sprintf(risp_t, "332 #%s :%s", ch_f->name, ch_f->topic);
                        } else
                            sprintf(risp_t, "482 #%s :Non sei operatore", ch_f->name);
                    } else
                        sprintf(risp_t, "421 topic #%s %s :Sintassi errata", id_stanza, nuovo_topico);
                }
            } else
                sprintf(risp_t, "403 #%s :Non esiste", id_stanza);

            pthread_mutex_unlock(&lock_dati);
        } else
            sprintf(risp_t, "403 %s :Nome canale non valido", id_stanza);
    } else
        strcpy(risp_t, "461 topic :Servono più parametri");

    invia_risposta_client(fd, risp_t);
}

void azione_quit(int fd) {
    bool presente = false;

    pthread_mutex_lock(&lock_dati);

    for (int i = 0; i < gruppo_canali.size; i++) {
        if (controlla_membro(&gruppo_canali.array[i], fd)) {
            rimuovi_da_canale(fd, &gruppo_canali.array[i]);
        }
    }
    for (int i = 0; i < gruppo_utenti.size; i++) {
        if (gruppo_utenti.array[i].sockfd == fd) {
            presente = true;
        }
        if (presente && i < gruppo_utenti.size - 1) {
            gruppo_utenti.array[i] = gruppo_utenti.array[i + 1];
        }
    }
    if (presente) {
        gruppo_utenti.size--;
        gruppo_utenti.array = realloc(gruppo_utenti.array, gruppo_utenti.size * sizeof(user));
        printf("Scollegato socket %d\n", fd);
    }
    pthread_mutex_unlock(&lock_dati);
}

void azione_privmsg(int fd, char* destinatari, char* corpo_testo) {
    char buffer_m[BUFFER_SIZE - 2];
    bool terminato = false;
    user *u_invio;

    pthread_mutex_lock(&lock_dati);

    u_invio = trova_utente_da_fd(fd);
    if (controlla_finale(corpo_testo) && strlen(corpo_testo) > 1) {
        corpo_testo++;
        if (strlen(destinatari) > 0 && controlla_valido(destinatari)) {
            if (u_invio != NULL) {
                do {
                    char *singolo_dest = destinatari;
                    destinatari = strchr(destinatari, ',');
                    if (destinatari == NULL)
                        terminato = true;
                    else {
                        destinatari[0] = '\0';
                        destinatari++;
                    }

                    if (singolo_dest[0] == '#')
                        spedisci_a_canale(++singolo_dest, u_invio, corpo_testo);
                    else
                        spedisci_a_utente(singolo_dest, u_invio, corpo_testo);
                } while (!terminato);
            } else {
                sprintf(buffer_m, "451 privmsg :Non sei registrato");
                invia_risposta_client(fd, buffer_m);
            }
        } else {
            sprintf(buffer_m, "411 privmsg :Nessun destinatario dato");
            invia_risposta_client(fd, buffer_m);
        }
    } else {
        sprintf(buffer_m, "412 privmsg :Testo da mandare assente");
        invia_risposta_client(fd, buffer_m);
    }

    pthread_mutex_unlock(&lock_dati);
}