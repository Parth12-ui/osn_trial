#ifndef JOBS_H
#define JOBS_H

#include <sys/types.h>

typedef enum {
    JOB_RUNNING,
    JOB_STOPPED,
} JobState;

// This is now a node in our linked list of jobs
typedef struct JobNode {
    pid_t pgid;    // Process Group ID for the whole job
    int jid;       // Job ID (e.g., 1, 2, 3)
    char name[256];
    JobState state;
    struct JobNode* next; // Pointer to the next job in the list
} Job;

// Function prototypes for managing the job list
Job* add_job(pid_t pgid, const char* name);
void update_and_reap_jobs();
void handle_activities();
Job* find_job_by_id(int jid);
void update_job_state(pid_t pgid, JobState state);


#endif // JOBS_H