#include "database.h"

t_translation *load_translations(const char *filename) {
    static t_translation db[MAX_TRANSLATIONS];
    static bool imported = false;

    if (imported)
        return db;
    int fd = open(filename,O_RDONLY);
    if (fd < 0)
        return NULL;

    char buffer;
    char line[MAX_STR_LEN];
    int i = 0;
    int pos = 0;

    while (read(fd,&buffer,1) == 1 && i < MAX_TRANSLATIONS - 1) {
        if (buffer == '\n') {
            line[pos] = '\0';

            char *delimeter = strchr(line, '=');
            if (delimeter) {
                *delimeter = '\0';
                strncpy(db[i].id, line, MAX_STR_LEN - 1);
                db[i].id[MAX_STR_LEN - 1] = '\0';

                strncpy(db[i].translation, delimeter + 1    , MAX_STR_LEN - 1);
                db[i].translation[MAX_STR_LEN - 1] = '\0';

                i++;
            }
            pos = 0;
        }
        else if (pos < MAX_STR_LEN - 1)
            line[pos++] = buffer;
    }
    close(fd);
    db[i].id[0] = '\0';
    imported = true;
    return db;
}

const char *translate(const char *id) {
    t_translation *db = load_translations("resource/lang/uk_UA.lang");

    if(!db) 
        return id;
    for (int i = 0; db[i].id[0] != '\0'; i++) {
        if (strcmp(db[i].id,id) == 0)
            return db[i].translation;
    }
    return id;
}
