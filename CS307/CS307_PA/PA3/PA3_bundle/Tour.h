#ifndef TOUR_H
#define TOUR_H

#include <semaphore.h>
#include <pthread.h>
#include <iostream>
#include <stdexcept>
#include <vector>

class Tour {
private:
    int requiredVisitors;        // Number of visitors required for a tour
    bool guidePresent;           // Whether a guide is present
    int currentVisitors;         // Count of visitors currently in the location
    bool tourInProgress;         // Indicates if a tour is currently happening
    pthread_t guideThread;       // Stores the thread ID of the guide, if applicable
    int tourCount;               // Tracks the number of completed tours

    sem_t siteSemaphore;         // Semaphore for controlling site access
    sem_t startSemaphore;        // Semaphore to synchronize starting the tour
    sem_t endSemaphore;          // Semaphore to synchronize leaving the site
    pthread_mutex_t stateMutex;  // Mutex for protecting shared state
    pthread_mutex_t outputMutex; // Mutex for synchronized printing

    void validateConstructorArgs(int visitors, int guide) {
        if (visitors <= 0 || (guide != 0 && guide != 1)) {
            throw std::invalid_argument("An error occurred.");
        }
    }

    void printSafe(const std::string& message) {
        pthread_mutex_lock(&outputMutex);
        std::cout << message << std::endl;
        pthread_mutex_unlock(&outputMutex);
    }

public:
    // Constructor
    Tour(int visitors, int guide) : requiredVisitors(visitors), guidePresent(guide), currentVisitors(0), tourInProgress(false), tourCount(0) {
        validateConstructorArgs(visitors, guide);
        sem_init(&siteSemaphore, 0, requiredVisitors + (guide ? 1 : 0));
        sem_init(&startSemaphore, 0, 0);
        sem_init(&endSemaphore, 0, 0);
        pthread_mutex_init(&stateMutex, nullptr);
        pthread_mutex_init(&outputMutex, nullptr);
    }

    // Destructor
    ~Tour() {
        sem_destroy(&siteSemaphore);
        sem_destroy(&startSemaphore);
        sem_destroy(&endSemaphore);
        pthread_mutex_destroy(&stateMutex);
        pthread_mutex_destroy(&outputMutex);
    }

    // Visitor arriving
    void arrive() {
        pthread_t tid = pthread_self();
        printSafe("Thread ID: " + std::to_string(tid) + " | Status: Arrived at the location.");

        sem_wait(&siteSemaphore); // Wait for availability in the site
        pthread_mutex_lock(&stateMutex);
        currentVisitors++;

        if (!tourInProgress && currentVisitors >= requiredVisitors + (guidePresent ? 1 : 0) && guidePresent == 1) {
            tourInProgress = true;
            tourCount++; 
            if (guidePresent) guideThread = tid; // Assign the guide if necessary
            printSafe("Thread ID: " + std::to_string(tid) + " | Status: There are enough visitors, the tour is starting.");
            for (int i = 0; i < currentVisitors; ++i) sem_post(&startSemaphore); // Allow all to start
        } else {
            printSafe("Thread ID: " + std::to_string(tid) + " | Status: Only " + std::to_string(currentVisitors) + " visitors inside, taking solo shots.");
        }

        pthread_mutex_unlock(&stateMutex);
    }

    // Start method (declared but not implemented as per instructions)
    void start();

    // Visitor leaving
    void leave() {
        pthread_t tid = pthread_self();

        pthread_mutex_lock(&stateMutex);

        if (!tourInProgress) {
            // Visitor leaving without a tour
            printSafe("Thread ID: " + std::to_string(tid) + " | Status: My camera ran out of memory while waiting, I am leaving.");
        } else if (guidePresent && pthread_equal(tid, guideThread)) {
            // Guide leaving: must print message and signal others to leave
            printSafe("Thread ID: " + std::to_string(tid) + " | Status: Tour guide speaking, the tour is over.");
            for (int i = 0; i < currentVisitors - 1; ++i) {
                sem_post(&endSemaphore); // Allow all other visitors to leave
            }
        } else {
            // Regular visitor waiting for guide to signal
            pthread_mutex_unlock(&stateMutex); // Unlock before waiting to avoid deadlocks
            sem_wait(&endSemaphore);
            pthread_mutex_lock(&stateMutex); // Re-lock to safely modify state
            printSafe("Thread ID: " + std::to_string(tid) + " | Status: I am a visitor and I am leaving.");
        }

        currentVisitors--;

        if (currentVisitors == 0) {
            if (tourInProgress && tourCount != 0) {
                std::cout << "Thread ID: " << tid << " | Status: All visitors have left, the new visitors can come." << std::endl;
            }
            tourInProgress = false;
            // Allow new visitors to enter
            for (int i = 0; i < requiredVisitors + (guidePresent ? 1 : 0); ++i) {
                sem_post(&siteSemaphore);
            }
        }

        pthread_mutex_unlock(&stateMutex);
    }
};

#endif // TOUR_H