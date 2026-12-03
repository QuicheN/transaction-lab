/* Test driver: runs all three scheduler functions on one schedule file. */
#include "../scheduler.h"

#include <stdlib.h>

static Database db;

static void run(const char *name, const Schedule *s,
                ScheduleResult (*fn)(const Schedule *, Database *))
{
    db_init(&db);
    ScheduleResult r = fn(s, &db);
    printf("%s: %s\n", name, r == DEADLOCK ? "DEADLOCK" : "VALID");
    if (r != DEADLOCK)
        print_schedule(&db.history);
}

int main(int argc, char **argv)
{
    static Schedule s;
    if (argc != 2) {
        fprintf(stderr, "usage: %s <case file>\n", argv[0]);
        return 1;
    }
    if (schedule_load(argv[1], &s) != 0) {
        fprintf(stderr, "could not load %s\n", argv[1]);
        return 1;
    }
    printf("serializable: %s\n", is_conflict_serializable(&s) ? "yes" : "no");
    run("2pl", &s, two_phase_locking);
    run("strict", &s, strict_two_phase_locking);
    return 0;
}
