#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdlib.h>
#include "headers/servizi.h"
#include <sys/socket.h>
#include "headers/globali.h"

extern users gruppo_utenti;
extern channels gruppo_canali;
extern pthread_mutex_t lock_dati;

bool controlla_valido(char *stringa) {
    if (stringa[0] != ':' && strchr(stringa, ' ') == NULL && strchr(stringa, '\r') == NULL && strchr(stringa, '\n') == NULL)
        return true;
    return false;
}

bool controlla_finale(char *stringa) {
    if (stringa[0] == ':' && strchr(stringa, '\r') == NULL && strchr(stringa, '\n') == NULL)
        return true;
    return false;
}

user *trova_utente_da_fd(int fd) {
    bool preso = false;
    int i = 0;
    while (!preso && i < gruppo_utenti.size) {
        if (fd == gruppo_utenti.array[i].sockfd)
            preso = true;
        else
            i++;
    }
    return preso ? &gruppo_utenti.array[i] : NULL;
}

user *trova_utente_da_nick(char *alias) {
    bool preso = false;
    int i = 0;
    while (!preso && i < gruppo_utenti.size) {
        if (!strcmp(alias, gruppo_utenti.array[i].nickname))
            preso = true;
        else
            i++;
    }
    return preso ? &gruppo_utenti.array[i] : NULL;
}

channel *trova_canale_da_nome(char *nome_c) {
    bool preso = false;
    int i = 0;
    while (!preso && i < gruppo_canali.size) {
        if (!strcmp(nome_c, gruppo_canali.array[i].name))
            preso = true;
        else
            i++;
    }
    return preso ? &gruppo_canali.array[i] : NULL;
}

void inserisci_in_canale(channel *c_ref, user *u_ref, int fd) {
    char r_buf[BUFFER_SIZE - 2] = {0};
    if (c_ref->n_members < MAX_MEMBERS) {
        int i = 0;
        bool esistente = false;
        sprintf(r_buf, "353 #%s :", c_ref->name);
        while (i < c_ref->n_members) {
            user *u_aux = trova_utente_da_fd(c_ref->fd_members[i]);
            strcat(r_buf, u_aux->nickname);
            strcat(r_buf, ",");
            if (c_ref->fd_members[i] == fd)
                esistente = true;
            i++;
        }
        if (esistente) {
            memset(r_buf, 0, BUFFER_SIZE - 2);
            sprintf(r_buf, "403 #%s :Fai già parte del canale", c_ref->name);
            invia_risposta_client(fd, r_buf);
        } else {
            c_ref->n_members++;
            if (c_ref->n_members == 1)
                c_ref->fd_members = malloc(sizeof(int));
            else
                c_ref->fd_members = realloc(c_ref->fd_members, c_ref->n_members * sizeof(int));

            c_ref->fd_members[c_ref->n_members - 1] = u_ref->sockfd;
            strcat(r_buf, u_ref->nickname);
            invia_risposta_client(fd, r_buf);
            memset(r_buf, 0, BUFFER_SIZE - 2);
            if (strlen(c_ref->topic) > 0)
                sprintf(r_buf, "332 #%s :%s", c_ref->name, c_ref->topic);
            else
                sprintf(r_buf, "331 #%s :Nessun argomento presente", c_ref->name);
            invia_risposta_client(fd, r_buf);
        }
    } else {
        sprintf(r_buf, "471 #%s :Canale pieno", c_ref->name);
        invia_risposta_client(fd, "471");
    }
}

bool controlla_membro(channel *c_ref, int fd) {
    bool trovato = false;
    int i = 0;
    while (!trovato && i < c_ref->n_members) {
        if (c_ref->fd_members[i] == fd)
            trovato = true;
        else
            i++;
    }
    return trovato;
}

char *estrai_nome_stanza(char *dest, char *orig) {
    char *inizio = strchr(orig, '#');
    inizio++;
    char *fine = strchr(inizio, ' ');
    if (fine == NULL)
        fine = strchr(inizio, ',');
    if (fine != NULL) {
        int len = (int)(fine - inizio);
        strncpy(dest, inizio, len);
        return ++fine;
    } else {
        strcpy(dest, inizio);
        return NULL;
    }
}

bool rimuovi_da_canale(int fd, channel *c_ref) {
    bool trovato = false;
    int i = 0;
    while (i < c_ref->n_members) {
        if (c_ref->fd_members[i] == fd)
            trovato = true;
        if (trovato && i < c_ref->n_members - 1)
            c_ref->fd_members[i] = c_ref->fd_members[i + 1];
        i++;
    }
    if (trovato) {
        c_ref->n_members--;
        if (c_ref->n_members > 0) {
            c_ref->fd_members = realloc(c_ref->fd_members, c_ref->n_members * sizeof(int));
            if (c_ref->fd_operator == fd)
                c_ref->fd_operator = -1;
        } else {
            bool eliminato = false;
            free(c_ref->fd_members);
            int j = 0;
            while (j < gruppo_canali.size) {
                if (&gruppo_canali.array[j] == c_ref)
                    eliminato = true;
                if (eliminato && j < gruppo_canali.size - 1)
                    gruppo_canali.array[j] = gruppo_canali.array[j + 1];
                j++;
            }
            if (eliminato) {
                gruppo_canali.size--;
                gruppo_canali.array = realloc(gruppo_canali.array, gruppo_canali.size * sizeof(channel));
            }
        }
    }
    return trovato;
}

void spedisci_a_canale(char *nome_c, user *u_mitt, char *testo) {
    char buf_s[BUFFER_SIZE - 2] = {0};
    channel *ch_target = trova_canale_da_nome(nome_c);
    if (ch_target != NULL) {
        if (controlla_membro(ch_target, u_mitt->sockfd)) {
            for (int i = 0; i < ch_target->n_members; i++) {
                if (ch_target->fd_members[i] != u_mitt->sockfd) {
                    sprintf(buf_s, "301 #%s - %s :%s", nome_c, u_mitt->nickname, testo);
                    invia_risposta_client(ch_target->fd_members[i], buf_s);
                }
            }
        } else {
            sprintf(buf_s, "442 %s :Non fai parte del canale", ch_target->name);
            invia_risposta_client(u_mitt->sockfd, buf_s);
        }
    } else {
        sprintf(buf_s, "401 %s :Canale inesistente", nome_c);
        invia_risposta_client(u_mitt->sockfd, buf_s);
    }
}

void spedisci_a_utente(char *alias, user *u_mitt, char *testo) {
    char buf_u[BUFFER_SIZE - 2];
    user *u_target = trova_utente_da_nick(alias);
    if (u_target != NULL) {
        sprintf(buf_u, "301 %s :%s", u_mitt->nickname, testo);
        invia_risposta_client(u_target->sockfd, buf_u);
    } else {
        sprintf(buf_u, "401 %s :Nickname inesistente", alias);
        invia_risposta_client(u_mitt->sockfd, buf_u);
    }
}