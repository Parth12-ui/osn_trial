#include "jobs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

static Job* job_list_head = NULL;
static int next_jid = 1; // Counter for unique job IDs

// Adds a new background job to our list
Job* add_job(pid_t pgid, const char* name) {
    Job* new_job = (Job*)malloc(sizeof(Job));
    if (!new_job) {
        perror("malloc failed");
        return NULL; // Return NULL on failure
    }

    new_job->pgid = pgid;
    new_job->jid = next_jid++;
    strncpy(new_job->name, name, sizeof(new_job->name) - 1);
    new_job->state = JOB_RUNNING;

    new_job->next = job_list_head;
    job_list_head = new_job;

    return new_job;
}

// Helper function to remove a job from the list by its JID
static void remove_job(int jid) {
    Job** current_ptr = &job_list_head;
    while (*current_ptr) {
        Job* entry = *current_ptr;
        if (entry->jid == jid) {
            *current_ptr = entry->next;
            free(entry);
            return;
        }
        current_ptr = &entry->next;
    }
}

// Helper function to find a job by its JID
Job* find_job_by_id(int jid) {
    for (Job* current = job_list_head; current != NULL; current = current->next) {
        if (current->jid == jid) {
            return current;
        }
    }
    return NULL;
}

// Helper to find a job by its PGID and update its state
void update_job_state(pid_t pgid, JobState state) {
    for (Job* current = job_list_head; current != NULL; current = current->next) {
        if (current->pgid == pgid) {
            current->state = state;
            return;
        }
    }
}


// Checks the status of all background jobs, removing any that have terminated
void update_and_reap_jobs() {
    int status;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED | WCONTINUED)) > 0) {
        Job* job = NULL;
        for (job = job_list_head; job != NULL; job = job->next) {
            if (job->pgid == pid) break;
        }

        if (job) {
            if (WIFEXITED(status)) {
                printf("[%d] %s with pid %d exited normally\n", job->jid, job->name, job->pgid);
                remove_job(job->jid);
            } 
            else if (WIFSIGNALED(status)) {
                printf("[%d] %s with pid %d exited abnormally\n", job->jid, job->name, job->pgid);
                remove_job(job->jid);
            } 
            else if (WIFSTOPPED(status)) {
                printf("Stopped %s\n", job->name);
                job->state = JOB_STOPPED;
            } 
            else if (WIFCONTINUED(status)) {
                job->state = JOB_RUNNING;
            }
        }
    }
}

// Comparison function for qsort to sort jobs by name
static int compare_jobs(const void* a, const void* b) {
    Job* job_a = *(Job**)a;
    Job* job_b = *(Job**)b;
    return strcmp(job_a->name, job_b->name);
}

// The implementation of the 'activities' command
void handle_activities() {
    update_and_reap_jobs(); // Clean up terminated jobs first

    int count = 0;
    for (Job* current = job_list_head; current != NULL; current = current->next) {
        count++;
    }

    if (count == 0) return;

    Job* jobs_to_print[count];
    int i = 0;
    for (Job* current = job_list_head; current != NULL; current = current->next) {
        jobs_to_print[i++] = current;
    }

    qsort(jobs_to_print, count, sizeof(Job*), compare_jobs);

    for (i = 0; i < count; i++) {
        Job* job = jobs_to_print[i];
        const char* state_str = (job->state == JOB_RUNNING) ? "Running" : "Stopped";
        printf("[%d] %s - %s\n", job->jid, job->name, state_str);
    }
}