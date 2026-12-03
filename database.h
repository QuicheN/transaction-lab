#ifndef DATABASE_H
#define DATABASE_H
#include "transaction.h"

typedef struct {
    int      values[NUM_ITEMS];    /* current value of each item       */
    bool     touched[NUM_ITEMS];   /* item was read or written         */
    bool     committed[MAX_TSNS];  /* transaction has committed        */
    Schedule history;              /* every operation, execution order */
} Database;

void db_init(Database *db);
int db_read(Database *db, int tsn, char item);
void db_write(Database *db, int tsn, char item, int value);
void db_commit(Database *db, int tsn);
void db_execute(Database *db, const Operation *op);
void db_print_state(const Database *db);

#endif
