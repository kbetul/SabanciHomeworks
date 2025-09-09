#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include "wbq.h"
#include "constants.h"

static int HIGH_WATERMARK = INITIAL_HIGH_WATERMARK;
static int LOW_WATERMARK = INITIAL_LOW_WATERMARK;

WorkBalancerQueue* createQueue(int core_id) {
    WorkBalancerQueue* q = (WorkBalancerQueue*)malloc(sizeof(WorkBalancerQueue));
    q->head = NULL;
    q->tail = NULL;
    q->size = 0;
    q->core_id = core_id;
    pthread_mutex_init(&q->lock, NULL);
    pthread_mutex_init(&q->size_lock, NULL);
    return q;
}

void destroyQueue(WorkBalancerQueue* q) {
    pthread_mutex_destroy(&q->lock);
    pthread_mutex_destroy(&q->size_lock);
    QueueNode* current = q->head;
    while (current != NULL) {
        QueueNode* temp = current;
        free(temp->task->task_id);
        free(temp->task);
        current = current->next;
        free(temp);
    }
    free(q);
}

int isQueueEmpty(WorkBalancerQueue* q) {
    pthread_mutex_lock(&q->size_lock);
    int empty = (q->size == 0);
    pthread_mutex_unlock(&q->size_lock);
    return empty;
}

void submitTask(WorkBalancerQueue* q, Task* _task) {
    if (_task == NULL) return;

    QueueNode* newNode = (QueueNode*)malloc(sizeof(QueueNode));
    newNode->task = _task;
    newNode->next = NULL;

    pthread_mutex_lock(&q->lock);
    if (q->tail == NULL) {
        q->head = newNode;
        q->tail = newNode;
    } else {
        q->tail->next = newNode;
        q->tail = newNode;
    }
    pthread_mutex_unlock(&q->lock);

    pthread_mutex_lock(&q->size_lock);
    q->size++;
    pthread_mutex_unlock(&q->size_lock);
}

Task* fetchTask(WorkBalancerQueue* q) {
    Task* result = NULL;

    pthread_mutex_lock(&q->lock);
    if (q->head != NULL) {
        QueueNode* temp = q->head;
        result = temp->task;
        q->head = q->head->next;
        if (q->head == NULL) q->tail = NULL;
        free(temp);
    }
    pthread_mutex_unlock(&q->lock);

    if (result != NULL) {
        pthread_mutex_lock(&q->size_lock);
        q->size--;
        pthread_mutex_unlock(&q->size_lock);
    }

    return result;
}

Task* fetchTaskFromTail(WorkBalancerQueue* q) {
    Task* result = NULL;

    pthread_mutex_lock(&q->lock);
    if (q->tail != NULL) {
        // Traverse the queue to find the node before the tail
        QueueNode* current = q->head;
        QueueNode* prev = NULL;
        while (current != NULL && current->next != NULL) {
            prev = current;
            current = current->next;
        }

        if (current == q->head) {  // Single element in the queue
            result = q->head->task;
            free(q->head);
            q->head = q->tail = NULL;
        } else if (prev != NULL) {
            result = current->task;
            free(current);
            prev->next = NULL;
            q->tail = prev;
        }
    }
    pthread_mutex_unlock(&q->lock);

    if (result != NULL) {
        pthread_mutex_lock(&q->size_lock);
        q->size--;
        pthread_mutex_unlock(&q->size_lock);
    }

    return result;
}

Task* fetchTaskFromOthers(WorkBalancerQueue** queues, int num_cores, int my_id) {
    Task* result = NULL;
    int max_queue_index = -1;
    int max_size = LOW_WATERMARK;

    for (int i = 0; i < num_cores; i++) {
        if (i == my_id) continue;

        pthread_mutex_lock(&queues[i]->size_lock);
        if (queues[i]->size > max_size) {
            max_size = queues[i]->size;
            max_queue_index = i;
        }
        pthread_mutex_unlock(&queues[i]->size_lock);
    }

    if (max_queue_index != -1) {
        result = fetchTaskFromTail(queues[max_queue_index]);
        if (result) {
            result->cache_warmed_up = 0.0;
        }
    }

    return result;
}


void adjustWatermarks(WorkBalancerQueue** queues, int num_cores) {
    int total_tasks = 0;

    for (int i = 0; i < num_cores; i++) {
        pthread_mutex_lock(&queues[i]->size_lock);
        total_tasks += queues[i]->size;
        pthread_mutex_unlock(&queues[i]->size_lock);
    }

    int average_tasks = total_tasks / num_cores;
    HIGH_WATERMARK = average_tasks + 5;
    LOW_WATERMARK = average_tasks > 5 ? average_tasks - 5 : 0;
}
