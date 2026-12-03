#ifndef SCHEDULER_H
#define SCHEDULER_H
#include "database.h"
#include "transaction.h"

typedef enum {
    VALID = 0,
    DEADLOCK = 1
} ScheduleResult;

bool is_conflict_serializable(const Schedule *s);
ScheduleResult two_phase_locking(const Schedule *s, Database *db);
ScheduleResult strict_two_phase_locking(const Schedule *s, Database *db);


#endif