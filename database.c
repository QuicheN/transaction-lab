#include "database.h"

#include <stdlib.h>

void db_init(Database *db)
{
    for (int i = 0; i < NUM_ITEMS; i++) {
        db->values[i] = 0;
        db->touched[i] = false;
    }
    for (int t = 0; t < MAX_TSNS; t++)
        db->committed[t] = false;
    schedule_init(&db->history);
}

static void record(Database *db, int tsn, OpType type, char item, int value)
{
    Operation op = { .tsn = tsn, .type = type, .item = item, .value = value };
    if (schedule_append(&db->history, op) != 0) {
        fprintf(stderr, "database: history full (more than %d operations)\n",
                MAX_OPS);
        exit(2);
    }
}

int db_read(Database *db, int tsn, char item)
{
    int i = item_index(item);
    db->touched[i] = true;
    record(db, tsn, OP_READ, item, 0);
    return db->values[i];
}

void db_write(Database *db, int tsn, char item, int value)
{
    int i = item_index(item);
    db->touched[i] = true;
    db->values[i] = value;
    record(db, tsn, OP_WRITE, item, value);
}

void db_commit(Database *db, int tsn)
{
    db->committed[tsn] = true;
    record(db, tsn, OP_COMMIT, 0, 0);
}

void db_execute(Database *db, const Operation *op)
{
    switch (op->type) {
    case OP_READ:   
        db_read(db, op->tsn, op->item);             
        break;
    case OP_WRITE:  
        db_write(db, op->tsn, op->item, op->value); 
        break;
    case OP_COMMIT: 
        db_commit(db, op->tsn);                    
        break;
    }
}

void db_print_state(const Database *db)
{
    for (int i = 0; i < NUM_ITEMS; i++)
        if (db->touched[i])
            printf("%c=%d ", 'A' + i, db->values[i]);
    printf("\n");
}