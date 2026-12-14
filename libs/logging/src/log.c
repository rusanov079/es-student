#include "logging/log.h"

// префикс строки журнала: уровень, функция на C и номер строки исходника
void log_prefix(const char *level, const char *function, int line) {
    printf("%s %s:%d ", level, function, line);
}
