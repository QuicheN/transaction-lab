#ifndef TRANSACTION_H
#define TRANSACTION_H


#include <stdbool.h>
#include <stdio.h>

#define MAX_OPS 256
#define MAX_TSNS 16
#define NUM_ITEMS 26

typedef enum { OP_READ, OP_WRITE, OP_COMMIT } OpType;

typedef struct {
    int    tsn;    /* transaction id        */
    OpType type;   /* read, write or commit */
    char   item;   /* 'A'..'Z'              */
    int    value;  /* value written         */
} Operation;

typedef struct {
    Operation ops[MAX_OPS];
    int       count;
} Schedule;

void schedule_init(Schedule *s);
int schedule_append(Schedule *s, Operation op);
int schedule_load(const char *path, Schedule *s);
void op_format(const Operation *op);
void print_schedule(const Schedule *s);
int item_index(char item);
bool ops_conflict(const Operation *a, const Operation *b);

#endif