#include "leaderboard_client.h"
#include "database.h"

//надає всі потрібні змінні для роботи client 
static t_tls_client *get_tls_client(void) {
    static t_tls_client client;
    return &client;
}

// Створює підключення до серверу. -1 помилка 0 все ок
static int init_connection(t_tls_client *client) {
    SSL_library_init();
    OpenSSL_add_all_algorithms();

    client->ctx = SSL_CTX_new(TLS_client_method());
    if (!client->ctx)
        return -1;

    if (SSL_CTX_use_certificate_file(client->ctx, "resource/client/client.pem", SSL_FILETYPE_PEM) <= 0) {
        SSL_CTX_free(client->ctx);
        return -1;
    }

    if (SSL_CTX_use_PrivateKey_file(client->ctx, "resource/client/client.key",SSL_FILETYPE_PEM) <= 0) {
        SSL_CTX_free(client->ctx);
        return -1;
    }

    if (!SSL_CTX_check_private_key(client->ctx)) {
        SSL_CTX_free(client->ctx);
        return -1;
    }

    if (!SSL_CTX_load_verify_locations(client->ctx, "resource/client/CA.pem", NULL)) {
        SSL_CTX_free(client->ctx);
        return -1;
    }

    SSL_CTX_set_verify(client->ctx, SSL_VERIFY_PEER, NULL);
    struct hostent *host = gethostbyname(HOST);
    if (!host) {
        SSL_CTX_free(client->ctx);
        return -1;
    }

    client->sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (client->sockfd < 0) {
        SSL_CTX_free(client->ctx);
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr = *((struct in_addr *)host->h_addr_list[0]);

    if(connect(client->sockfd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        close(client->sockfd);
        SSL_CTX_free(client->ctx);
        return -1;
    }

    client->ssl = SSL_new(client->ctx);
    if (!client->ssl) {
        close(client->sockfd);
        SSL_CTX_free(client->ctx);
        return -1;
    }
    SSL_set_fd(client->ssl, client->sockfd);
    if (!SSL_set_tlsext_host_name(client->ssl, HOST)) {
        SSL_free(client->ssl);
        close(client->sockfd);
        SSL_CTX_free(client->ctx);
        return -1;
    }

    if (SSL_connect(client->ssl) <= 0) {
        SSL_free(client->ssl);
        close(client->sockfd);
        SSL_CTX_free(client->ctx);
        return -1;
    }

    // все пройшло успішно і є підключення до серверу!
    return 0;
}

//закриваємо підключення до сервера після роботи.
static void close_connection(t_tls_client *client) {
    SSL_shutdown(client->ssl);
    SSL_free(client->ssl);
    close(client->sockfd);
    SSL_CTX_free(client->ctx);
}

//надіслати запит щоб отримати raw database, 0 все ок -1 все погано
static int get_raw_database(char *name, char *buffer) {
    t_tls_client *client = get_tls_client();
    init_connection(client);
    //надсилаємо запит
    char request[512];
    snprintf(request, sizeof(request),
        "GET /?sortby=%s HTTP/1.1\r\n"
        "HOST: %s\r\n"
        "Connection: close\r\n\r\n",
        name, HOST);

    if (SSL_write(client->ssl, request, strlen(request)) <= 0)
        return -1;

    //читаємо відповідь
    int bytes;
    int total = 0;

    while ((bytes = SSL_read(client->ssl, buffer + total, BUFFER_SIZE - total - 1)) > 0) {
        total += bytes;
        if ((size_t)total >= BUFFER_SIZE - 1)
            break;
    }
    buffer[total] = '\0';
    char *body = strstr(buffer, "\r\n\r\n");
    if (!body)
        return -1;
    body += 4;
    memmove(buffer, body, strlen(body) + 1);
    close_connection(client);
    return 0;
}

//надіслати запит на встановлення нового рекорду
static int send_new_record(char *name, int value, char *table_name) {
    t_tls_client *client = get_tls_client();
    init_connection(client);
    char body[280];
    snprintf(body, sizeof(body),
        "name=%s\nvalue=%d",
        name, value);
    
    //надсилаємо запит
    char request[512];
    snprintf(request, sizeof(request),
        "POST /?type=%s HTTP/1.1\r\n"
        "HOST: %s\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        table_name, HOST, (int)strlen(body),body);

    int total = 0;
    int len = strlen(request);
    while (total < len) {
        int sent = SSL_write(client->ssl, request + total, len - total);
        if (sent <= 0)
            return -1;
        total += sent;
    }
    close_connection(client);
    return 0;
}

//записати raw database в файл
static int write_database_into_file(char *database, char *filename) {
    if (!database || !filename)
        return -1;
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    if (fd < 0)
        return -1;
    while (*database) {
        if (write(fd, database, 1) == -1) {
            close(fd);
            return -1;
        }
        database++;
    }
    close(fd);
    return 0;
}

//поверне 10 рекордів з даної категорії 
static t_name_with_value *get_records(char *name) {
    char temp[25]; 
    char raw_database[BUFFER_SIZE];
    t_entry db[21];
    static t_name_with_value result[10];

    get_raw_database(name, raw_database);
    snprintf(temp,25,"resource/client/%s.db",name);
    write_database_into_file(raw_database, temp);
    load_db(temp, db, 21);
    memset(temp, 0, sizeof(temp));
    for (int i = 1; i <= 10; i++) {
        snprintf(temp, sizeof(temp), "user_name_%d", i);
        strcpy(result[i - 1].name, get_string_from_db(temp, "Empty", db));
        snprintf(temp, sizeof(temp), "user_value_%d", i);
        result[i - 1].value = get_int_from_db(temp, 0, db);
    }
    return result;
}

//поверне 10 рекордів в таблиці money УВАГА! МАЄ СПІЛЬНИЙ БУФЕР З TIME
t_name_with_value *get_money_records(void) {
    return get_records("money");
}

//поверне 10 рекордів в таблиці time УВАГА! МАЄ СПІЛЬНИЙ БУФЕР З MONEY
t_name_with_value *get_time_records(void) {
    return get_records("time");
}

//надсилає новий рекорд на таблицю з money, повертає 0 коли ок та -1 коли все погано
int send_new_money_record(char *name, int value) {
    return send_new_record(name, value, "money");
}

//надсилає новий рекорд на таблицю з money, повертає 0 коли ок та -1 коли все погано
int send_new_time_record(char *name, int value) {
    return send_new_record(name, value, "time");
}
