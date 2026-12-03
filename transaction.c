#include "transaction.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

void schedule_init(Schedule *s)
{
    s->count = 0;
}


int schedule_append(Schedule *s, Operation op)
{
    if (s->count >= MAX_OPS)
        return -1;
    s->ops[s->count++] = op;
    return 0;
}

int item_index(char item)
{
    return item - 'A';
}

bool ops_conflict(const Operation *a, const Operation *b)
{
    if (a->type == OP_COMMIT || b->type == OP_COMMIT)
        return false;
    if (a->tsn == b->tsn || a->item != b->item)
        return false;
    return a->type == OP_WRITE || b->type == OP_WRITE;
}

void op_format(const Operation *op)
{
    switch (op->type) {
    case OP_READ:
        printf("R%d(%c)", op->tsn, op->item);
        break;
    case OP_WRITE:
        printf("W%d(%c=%d)", op->tsn, op->item, op->value);
        break;
    case OP_COMMIT:
        printf("C%d", op->tsn);
        break;
    }
}

void print_schedule(const Schedule *s)
{
    for (int i = 0; i < s->count; i++) {
        op_format(&s->ops[i]);
        if (i < s->count - 1)
            printf(", ");
    }
    printf("\n");
}

static int parse_line(const char *line, Operation *op)
{
    char kind;
    op->item = 0;
    op->value = 0;
    if (sscanf(line, "T%d %c %c %d", &op->tsn, &kind, &op->item, &op->value) < 2)
        return -1;
    if (op->tsn < 1 || op->tsn >= MAX_TSNS)
        return -1;
    if (kind == 'C') {
        op->type = OP_COMMIT;
        return 0;
    }
    if (op->item < 'A' || op->item > 'Z')
        return -1;
    op->type = (kind == 'W') ? OP_WRITE : OP_READ;
    return 0;
}

int schedule_load(const char *path, Schedule *s)
{
    FILE *f = fopen(path, "r");
    if (!f)
        return -1;

    char line[256];
    schedule_init(s);
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '\n' || line[0] == '#')
            continue;
        Operation op;
        if (parse_line(line, &op) != 0) {
            fclose(f);
            return -1;
        }
        schedule_append(s, op);
    }
    fclose(f);
    return 0;
}