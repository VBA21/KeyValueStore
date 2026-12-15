/* test_protocol.c - verifica protocol_handle fara retea.
 * Fiecare caz: linia trimisa si inceputul raspunsului asteptat.
 * Compilare: gcc -Wall -Wextra -g -fsanitize=address test_protocol.c protocol.c -o test_protocol */
#include <stdio.h>
#include <string.h>
#include "protocol.h"

typedef struct {
    const char *line;
    const char *expect;   /* raspunsul trebuie sa inceapa cu acest text */
} test_case;

/* Scenarii independente: sesiunea se reia din ST_NORMAL la fiecare. */
static const test_case singles[] = {
    {"GET oras\n",                  "OK GET key=oras\n"},
    {"get oras\n",                  "OK get key=oras\n"},
    {"GET\n",                       "ERR too few arguments"},
    {"GET a b\n",                   "ERR too many arguments"},
    {"FOO\n",                       "ERR command not recognized"},
    {"\n",                          "ERR Empty command"},
    {"   \n",                       "ERR Empty command"},
    {"BEGIN x\n",                   "ERR too many arguments"},
    {"SET a 5 un text lung\n",      "OK SET key=a ttl=5 value=un text lung\n"},
    {"SET a 5\n",                   "ERR missing value"},
    {"SET a 5   \n",                "ERR missing value"},
    {"SET a abc x\n",               "ERR invalid TTL"},
    {"SET a 12ab x\n",              "ERR invalid TTL"},
    {"SET a -1 x\n",                "ERR invalid TTL"},
    {"SET a 3600 x\n",              "OK SET key=a ttl=3600 value=x\n"},
    {"SET a 999999 x\n",            "ERR invalid TTL"},
    {"SET a 5    salut\n",          "OK SET key=a ttl=5 value=salut\n"},
    {"SUBSCRIBE a\n",               "OK SUBSCRIBE key=a\n"},
    {"COMMIT\n",                    "ERR wrong command for current state"},
    {"ROLLBACK\n",                  "ERR wrong command for current state"},
    {"QUIT\n",                      "OK QUIT"},
};

/* Secventa pe aceeasi sesiune: arata cum se schimba starea. */
static const test_case sequence[] = {
    {"BEGIN\n",    "OK BEGIN"},
    {"BEGIN\n",    "ERR wrong command for current state"},
    {"SET a 1 x\n","OK SET"},
    {"COMMIT\n",   "OK return to ST_NORMAL"},
    {"COMMIT\n",   "ERR wrong command for current state"},
    {"BEGIN\n",    "OK BEGIN"},
    {"ROLLBACK\n", "OK return to ST_NORMAL"},
    {"GET a\n",    "OK GET key=a\n"},
};

static int failures = 0;

static void run(session *s, const test_case *t)
{
    char buf[MAX_REPLY];
    memset(buf, 0, sizeof buf);
    protocol_handle(t->line, s, buf, sizeof buf);
    int ok = strncmp(buf, t->expect, strlen(t->expect)) == 0;
    int has_nl = buf[0] != '\0' && buf[strlen(buf) - 1] == '\n';
    if (!ok || !has_nl)
        failures++;
    char shown[64];
    snprintf(shown, sizeof shown, "%.*s", (int)strcspn(t->line, "\n"), t->line);
    char reply[MAX_REPLY];
    snprintf(reply, sizeof reply, "%.*s", (int)strcspn(buf, "\n"), buf);
    printf("%s %-28.28s -> %s\n", (ok && has_nl) ? "[ok]  " : "[FAIL]", shown, reply);
    if (!ok)
        printf("       asteptat: %s\n", t->expect);
    if (!has_nl)
        printf("       raspunsul nu se termina cu \\n\n");
}

int main(void)
{
    puts("--- cazuri independente ---");
    for (size_t i = 0; i < sizeof singles / sizeof singles[0]; i++) {
        session s = {-1, ST_NORMAL, 1};
        run(&s, &singles[i]);
        if (strncmp(singles[i].line, "QUIT", 4) == 0 && s.state != ST_CLOSED) {
            puts("[FAIL] dupa QUIT starea nu e ST_CLOSED");
            failures++;
        }
    }

    puts("--- secventa pe o singura sesiune ---");
    session s = {-1, ST_NORMAL, 2};
    for (size_t i = 0; i < sizeof sequence / sizeof sequence[0]; i++)
        run(&s, &sequence[i]);

    puts("--- cheie si valoare prea lungi ---");
    char big[2048];
    char key[200];
    memset(key, 'k', sizeof key); key[sizeof key - 1] = '\0';
    snprintf(big, sizeof big, "GET %s\n", key);
    test_case tk = {big, "ERR Key too long"};
    session s3 = {-1, ST_NORMAL, 3};
    run(&s3, &tk);
    char val[400];
    memset(val, 'v', sizeof val); val[sizeof val - 1] = '\0';
    char big2[2048];
    snprintf(big2, sizeof big2, "SET a 5 %s\n", val);
    test_case tv = {big2, "ERR value out of bounds"};
    run(&s3, &tv);

    printf("\n%s (%d esecuri)\n", failures ? "EXISTA ESECURI" : "TOATE TESTELE AU TRECUT", failures);
    return failures != 0;
}
