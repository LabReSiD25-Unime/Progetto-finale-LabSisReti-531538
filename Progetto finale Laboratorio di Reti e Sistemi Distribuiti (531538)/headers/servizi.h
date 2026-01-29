#ifndef SERVIZI_H
#define SERVIZI_H

#include <stdbool.h>
#include "globali.h"

#define SIZE_CHANNEL_NAME 201
#define SIZE_NICKNAME 10
#define SIZE_TOPIC 301
#define MAX_CHANNELS 400
#define MAX_USERS 1000
#define MAX_JOINED_CHANNELS 20
#define MAX_MEMBERS 100

typedef struct {
    int sockfd;
    char nickname[SIZE_NICKNAME];
} user;

typedef struct {
    user *array;
    int size;
} users;

typedef struct {
    char name[SIZE_CHANNEL_NAME];
    int fd_operator;
    int *fd_members;
    int n_members;
    char topic[SIZE_TOPIC];
} channel;

typedef struct {
    channel *array;
    int size;
} channels;

// Funzione di utilità esterna (da utils_server.c)
void invia_risposta_client(int fd, char testo[]);

// Funzioni implementate in utils_servizi.c
bool controlla_valido(char *stringa);
bool controlla_finale(char *stringa);
user *trova_utente_da_fd(int fd);
user *trova_utente_da_nick(char *alias);
channel *trova_canale_da_nome(char *nome_c);
void inserisci_in_canale(channel *c_ref, user *u_ref, int fd);
bool controlla_membro(channel *c_ref, int fd);
char *estrai_nome_stanza(char *dest, char *orig);
bool rimuovi_da_canale(int fd, channel *c_ref);
void spedisci_a_canale(char *nome_c, user *u_mitt, char *testo);
void spedisci_a_utente(char *alias, user *u_mitt, char *testo);

#endif //SERVIZI_H