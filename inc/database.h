#pragma once
#include <fcntl.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#define MAX_STR_LEN 256
#define MAX_TRANSLATIONS 100
#define MAX_SETTINGS 10

typedef enum {
    NONE,
    TYPE_INT,
    TYPE_STRING
} t_type;

typedef union {
    int integer;
    char string[MAX_STR_LEN];
} t_value;

typedef struct {
    char id[MAX_STR_LEN];
    t_type type;
    t_value value;
} t_entry;

/*
Використання:
На початку запуска програми в функцію load_tra.... повнен бути переданий шлях до файла локалізації
Після цього можна користуватися функцією translate і вона буде повератти переклад ключа який був наданий їй
ЯКЩО використовувати функцію translate без load_tra.... то автоматично буде загружено uk_UA.lang файл
*/

//загружає локалізацію з наданого файлу, return value можна ігнорувати і не зберігати
t_entry *load_translations(const char *filename);

//вертає string відопвідного ID або вертає ID якщо такого string не знайдено
const char *translate(const char *id);

/*
Використання: 
get_string/get_int: вертають int/string відповідного id, якщо такого не знайдено вертають default_value
set_string/set_string: записують в базу даних наданий value за наданим id. Повертають 0 при успіху, -1 при невдачі
*/

//повертає string згідно id з settings, якщо не знайдено повертає default value;
const char *get_string(const char *id, const char *default_value);

//повертає int згідно id з settings, якщо не знайдено повертає default value;
int get_int(const char *id, const int default_value);

//встановлює string за вказиним id, повертає 0 якщо все ок або -1 якщо ні
int set_string(const char *id, const char *value);

//встановлює int за вказиним id, повертає 0 якщо все ок або -1 якщо ні
int set_int(const char *id, int value);

//повертає кількість імпортованих обєктів або -1 при помилці
int load_db(const char *filename, t_entry *db, const int size);

//повертає string згідно id з наданої db, якщо не знайдено повертає default value;
const char *get_string_from_db(const char *id, const char *default_value, t_entry *db);

//повертає int згідно id з наданої db, якщо не знайдено повертає default value;
int get_int_from_db(const char *id, const int default_value, t_entry *db);
