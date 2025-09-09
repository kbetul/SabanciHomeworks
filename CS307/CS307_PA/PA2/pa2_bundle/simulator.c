#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include "wbq.h"
#include "constants.h"

extern int stop_threads;
extern WorkBalancerQueue** processor_queues;

void* processJobs(void* arg) {
    ThreadArguments* my_arg = (ThreadArguments*)arg;
    WorkBalancerQueue* my_queue = my_arg->q;
    int my_id = my_arg->id;

    while (!stop_threads) {
        Task* task = fetchTask(my_queue);

        if (task == NULL) {
            adjustWatermarks(processor_queues, NUM_CORES); // Adjust thresholds dynamically
            task = fetchTaskFromOthers(processor_queues, NUM_CORES, my_id);
        }

        if (task != NULL) {
            executeJob(task, my_queue, my_id);

            if (task->task_duration <= 0) {
                free(task->task_id);
                free(task);
            } else {
                submitTask(my_queue, task);
            }
        } else {
            usleep(1000); // Avoid busy waiting
        }
    }

    destroyQueue(my_queue);
    free(my_arg);
    return NULL;
}

void initSharedVariables() {
    processor_queues = (WorkBalancerQueue**)malloc(NUM_CORES * sizeof(WorkBalancerQueue*));
    for (int i = 0; i < NUM_CORES; i++) {
        processor_queues[i] = createQueue(i);
    }
}
