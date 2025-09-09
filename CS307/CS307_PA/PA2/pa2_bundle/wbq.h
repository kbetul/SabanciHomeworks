#ifndef WBQ_H
#define WBQ_H

#include <pthread.h>

typedef struct WorkBalancerQueue WorkBalancerQueue;
typedef struct QueueNode QueueNode;
typedef struct ThreadArguments ThreadArguments;

typedef struct Task {
    char* task_id;
    int task_duration;
    double cache_warmed_up;
    WorkBalancerQueue* owner;
} Task;

struct QueueNode {
    Task* task;
    QueueNode* next;
};

struct WorkBalancerQueue {
    QueueNode* head;
    QueueNode* tail;
    int size;
    pthread_mutex_t lock;
    int core_id;
    pthread_mutex_t size_lock;
};

typedef struct ThreadArguments {
    WorkBalancerQueue* q;
    int id;
} ThreadArguments;

#define INITIAL_HIGH_WATERMARK 20
#define INITIAL_LOW_WATERMARK 10

void submitTask(WorkBalancerQueue* q, Task* _task);
Task* fetchTask(WorkBalancerQueue* q);
Task* fetchTaskFromOthers(WorkBalancerQueue** queues, int num_cores, int my_id);

WorkBalancerQueue* createQueue(int core_id);
void destroyQueue(WorkBalancerQueue* q);
int isQueueEmpty(WorkBalancerQueue* q);

void adjustWatermarks(WorkBalancerQueue** queues, int num_cores);
void executeJob(Task* task, WorkBalancerQueue* my_queue, int my_id);
void* processJobs(void* arg);
void initSharedVariables();

#endif
