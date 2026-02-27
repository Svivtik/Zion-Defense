#pragma once

#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <openssl/ssl.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>

#define HOST "endgame.maky.pp.ua"
#define PORT 8658
#define BUFFER_SIZE 8192

typedef struct {
    SSL_CTX *ctx;
    int sockfd;
    SSL *ssl;
} t_tls_client;

typedef struct {
    char name[256];
    int value;
} t_name_with_value;

//поверне 10 рекордів в таблиці money УВАГА! МАЄ СПІЛЬНИЙ БУФЕР З TIME
t_name_with_value *get_money_records(void);

//поверне 10 рекордів в таблиці time УВАГА! МАЄ СПІЛЬНИЙ БУФЕР З MONEY
t_name_with_value *get_time_records(void);

//надсилає новий рекорд на таблицю з money, повертає 0 коли ок та -1 коли все погано
int send_new_money_record(char *name, int value);

//надсилає новий рекорд на таблицю з money, повертає 0 коли ок та -1 коли все погано
int send_new_time_record(char *name, int value);
