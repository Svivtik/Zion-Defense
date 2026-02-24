#pragma once
#include <fcntl.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#define MAX_STR_LEN 256
#define MAX_TRANSLATIONS 100

typedef struct {
    char id[MAX_STR_LEN];
    char translation[MAX_STR_LEN];
} t_translation;

/*
Використання:
На початку запуска програми в функцію load_tra.... повнен бути переданий шлях до файла локалізації
Після цього можна користуватися функцією translate і вона буде повератти переклад ключа який був наданий їй
ЯКЩО використовувати функцію translate без load_tra.... то автоматично буде загружено uk_UA.lang файл
*/
t_translation *load_translations(const char *filename);
const char *translate(const char *id);
