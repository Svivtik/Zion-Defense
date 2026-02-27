#include "database.h"

//переробляє '\\' та 'n' в справжній '\n' 
static void unescape_string(char *s) {
    char *src = s; 
    char *dst = s;

    while (*src) {
        if (src[0] == '\\' && src[1] == 'n') {
            *dst++ = '\n';
            src += 2;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

//перероблює '\n' в '\\' та 'n' 
static void write_escaped(int fd, const char *s) {
    while (*s) {
        if (*s == '\n')
            write(fd, "\\n", 2);
        else
            write(fd, s, 1);
        s++;
    }
}

//друкує int в даний дескриптор
static void write_int(int fd, int n) {
    long long_n = n;
    long duplicate = long_n;
    int division = 1;
    char c;

    if (n < 0) {
        long_n = -long_n;
        duplicate = long_n;
        c = '-';
        write(fd,&c,1);
    }
    while (duplicate > 9) {
        duplicate = duplicate / 10;
        division = division * 10;
    }
    while (division != 0) {
        c = ((long_n / division) % 10) + 48;
        write(fd,&c,1);
        division = division / 10;
    }
}

//друкує str в даний дескриптор
static void write_str(int fd, const char *s) {
    write(fd, s, strlen(s));
}

//повертає кількість імпортованих обєктів або -1 при помилці
int load_db(const char *filename, t_entry *db, const int size) {
    int fd = open(filename,O_RDONLY);
    if (fd < 0)
        return -1;

    char buffer;
    char line[MAX_STR_LEN];
    int i = 0;
    int pos = 0;
    while (read(fd,&buffer,1) == 1 && i < size - 1) {
        if (buffer == '\n') {
            line[pos] = '\0';

            // id:type=value
            char *type_delimeter = strchr(line, ':');
            char *value_delimeter = strchr(line, '=');

            if (type_delimeter && value_delimeter && type_delimeter < value_delimeter) {
                *type_delimeter = '\0';
                *value_delimeter = '\0';

                strncpy(db[i].id, line, MAX_STR_LEN - 1);
                db[i].id[MAX_STR_LEN - 1] = '\0';

                char *type_str = type_delimeter + 1;
                char *value_str = value_delimeter + 1;

                if (strcmp(type_str, "int") == 0) {
                    db[i].type = TYPE_INT;
                    db[i].value.integer = atoi(value_str);
                }
                else if (strcmp(type_str, "string") == 0) {
                    db[i].type = TYPE_STRING;
                    strncpy(db[i].value.string, value_str, MAX_STR_LEN - 1);
                    unescape_string(db[i].value.string);
                    db[i].value.string[MAX_STR_LEN -1] = '\0';
                }
                i++;
            }
            pos = 0;
        }
        else if (pos < MAX_STR_LEN - 1)
            line[pos++] = buffer;
    }
    close(fd);
    db[i].id[0] = '\0';
    return i;
}

//записує дану db в даний файл. якщо все успішно повертає 0. якщо ні -1
static int save_db(const char *filename, t_entry *db) {
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
        return -1;
    
    for (int i = 0; db[i].id[0] != '\0'; i++) {
        write_str(fd, db[i].id);
        write_str(fd, ":");
        
        if (db[i].type == TYPE_INT) {
            write_str(fd, "int=");
            write_int(fd, db[i].value.integer);
        }
        else if (db[i].type == TYPE_STRING) {
            write_str(fd, "string=");
            write_escaped(fd, db[i].value.string);
        }
        write_str(fd, "\n");
    }
    close(fd);
    return 0;
}

//повертає entry який має потрібний id
static t_entry *find_entry(const char *id, t_entry *db) {
    if (!db)
        return NULL;
    for(int i = 0; db[i].id[0] != '\0'; i++) {
        if (strcmp(db[i].id, id) == 0)
            return &db[i];
    }
    return NULL;
}

//вертає db settings
static t_entry *load_settings(void) {
    static t_entry db[MAX_SETTINGS];
    static bool imported = false;
    int status;

    if (imported)
        return db;
    status = load_db("resource/settings.db", db, MAX_SETTINGS);
    if (status < 0)
        return NULL;
    imported = true;
    return db;
}

//встановлює string за вказиним id, повертає 0 якщо все ок або -1 якщо ні
int set_string(const char *id, const char *value) {
    t_entry *db = load_settings();
    t_entry *entry;

    if (!db)
        return -1;
    entry = find_entry(id, db);
    if (entry) {
        if (entry->type != TYPE_STRING)
            return -1;
        strncpy(entry->value.string, value, MAX_STR_LEN -1);
        entry->value.string[MAX_STR_LEN -1] = '\0';
        return save_db("resource/settings.db",db);
    }
    int i = 0;
    while (i < MAX_SETTINGS && db[i].id[0] != '\0')
        i++;
    if (i>= MAX_SETTINGS -1)
        return -1;
    strncpy(db[i].id, id, MAX_STR_LEN -1);
    db[i].id[MAX_STR_LEN -1] = '\0';
    db[i].type = TYPE_STRING;
    strncpy(db[i].value.string, value, MAX_STR_LEN -1);
    db[i].value.string[MAX_STR_LEN -1] = '\0';
    db[i + 1].id[0] = '\0';
    return save_db("resource/settings.db",db);
}

//встановлює int за вказиним id, повертає 0 якщо все ок або -1 якщо ні
int set_int(const char *id, int value) {
    t_entry *db = load_settings();
    t_entry *entry;

    if (!db)
        return -1;
    entry = find_entry(id, db);
    if (entry) {
        if (entry->type != TYPE_INT)
            return -1;
        entry->value.integer = value;
        return save_db("resource/settings.db",db);
    }
    int i = 0;
    while (i < MAX_SETTINGS && db[i].id[0] != '\0')
        i++;
    if (i>= MAX_SETTINGS -1)
        return -1;
    strncpy(db[i].id, id, MAX_STR_LEN -1);
    db[i].id[MAX_STR_LEN -1] = '\0';
    db[i].type = TYPE_INT;
    db[i].value.integer = value;
    db[i + 1].id[0] = '\0';
    return save_db("resource/settings.db",db);
}

//повертає int згідно id з наданої db, якщо не знайдено повертає default value;
int get_int_from_db(const char *id, const int default_value, t_entry *db) {
    t_entry *entry;

    if (!db)
        return default_value;
    entry = find_entry(id,db);
    if (entry && entry->type == TYPE_INT)
        return entry->value.integer;
    return default_value;
}
//повертає string згідно id з наданої db, якщо не знайдено повертає default value;
const char *get_string_from_db(const char *id, const char *default_value, t_entry *db) {
    t_entry *entry;

    if (!db)
        return default_value;
    entry = find_entry(id,db);
    if (entry && entry->type == TYPE_STRING)
        return entry->value.string;
    return default_value;
}

//повертає int згідно id з settings, якщо не знайдено повертає default value;
int get_int(const char *id, const int default_value) {
    return(get_int_from_db(id, default_value, load_settings()));
}

//повертає string згідно id з settings, якщо не знайдено повертає default value;
const char *get_string(const char *id, const char *default_value) {
    return(get_string_from_db(id, default_value, load_settings()));
}

//-----------------------------переклад----------------------------------
t_entry *load_translations(const char *filename) {
    static t_entry db[MAX_TRANSLATIONS];
    static bool imported = false;
    int status;

    if (imported)
        return db;
    status = load_db(filename, db, MAX_TRANSLATIONS);
    if (status < 0)
        return NULL;
    imported = true;
    return db;
}

const char *translate(const char *id) {
    t_entry *db = load_translations("resource/lang/uk_UA.lang");
    t_entry *entry;

    if(!db)
        return id;
    entry = find_entry(id,db);
    if (entry && entry->type == TYPE_STRING)
        return entry->value.string;
    return id;
}
