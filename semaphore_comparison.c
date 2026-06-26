#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>

#define NUM_THREADS 5
#define RESOURCE_COUNT 3
#define ITERATIONS 1000

/* Global resources */
int shared_counter = 0;
int resource_pool = RESOURCE_COUNT;  /* 3 resources available */

/* Semaphores */
sem_t binary_sem;      /* Binary semaphore for mutual exclusion */
sem_t counting_sem;    /* Counting semaphore for resource management */
pthread_mutex_t mutex_lock;

/* Statistics */
typedef struct {
    long total_time_ms;
    int operations;
} performance_stats_t;

performance_stats_t binary_stats = {0, 0};
performance_stats_t counting_stats = {0, 0};
performance_stats_t mutex_stats = {0, 0};

/**
 * Get current time in milliseconds
 */
long get_time_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

/**
 * Display program header
 */
void display_header() {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║ Practical Session 3: Semaphore Implementation in C    ║\n");
    printf("║  Compare Mutex Locks vs Semaphores Performance       ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");
    printf("Objective:\n");
    printf("  1. Understand binary vs counting semaphores\n");
    printf("  2. Compare mutex locks with semaphores\n");
    printf("  3. Analyze performance and use cases\n\n");
    printf("Test Configuration:\n");
    printf("  • Number of threads: %d\n", NUM_THREADS);
    printf("  • Iterations per thread: %d\n", ITERATIONS);
    printf("  • Available resources: %d\n\n", RESOURCE_COUNT);
}

/* ============================================================ */
/*           TEST 1: BINARY SEMAPHORE (Mutual Exclusion)       */
/* ============================================================ */

/**
 * Binary semaphore test function
 * Uses binary semaphore (0 or 1) for mutual exclusion
 * Equivalent to a lock that only one thread can hold
 */
void* test_binary_semaphore(void* arg) {
    int thread_id = *(int*)arg;
    
    for (int i = 0; i < ITERATIONS; i++) {
        /* Wait: Decrement semaphore (blocks if already 0) */
        sem_wait(&binary_sem);
        
        /* CRITICAL SECTION: Simulate some work */
        shared_counter++;
        int temp = shared_counter;
        /* Intentional work to simulate critical section */
        for (int j = 0; j < 10; j++) temp = temp * 2;
        
        /* Post: Increment semaphore (wakes waiting threads) */
        sem_post(&binary_sem);
    }
    
    free(arg);
    pthread_exit(NULL);
}

/**
 * Run binary semaphore test
 */
void run_binary_semaphore_test() {
    printf("\n════════════════════════════════════════════════════════\n");
    printf("TEST 1: Binary Semaphore (Mutual Exclusion)\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("Binary Semaphore Characteristics:\n");
    printf("  • Value: 0 or 1\n");
    printf("  • Usage: Mutual exclusion (like mutex)\n");
    printf("  • Use Case: Critical section protection\n");
    printf("  • Performance: Slightly slower than mutex\n\n");
    
    shared_counter = 0;
    
    /* Initialize binary semaphore with value 1 */
    if (sem_init(&binary_sem, 0, 1) != 0) {
        perror("sem_init(binary) failed");
        exit(EXIT_FAILURE);
    }
    
    pthread_t threads[NUM_THREADS];
    long start_time = get_time_ms();
    
    /* Create threads */
    for (int i = 0; i < NUM_THREADS; i++) {
        int* id = (int*)malloc(sizeof(int));
        *id = i;
        if (pthread_create(&threads[i], NULL, test_binary_semaphore, (void*)id) != 0) {
            perror("pthread_create failed");
            exit(EXIT_FAILURE);
        }
    }
    
    /* Wait for all threads */
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    
    long end_time = get_time_ms();
    long elapsed = end_time - start_time;
    
    printf("Results:\n");
    printf("  • Final counter value: %d (expected: %d)\n", 
           shared_counter, NUM_THREADS * ITERATIONS);
    printf("  • Execution time: %ld ms\n", elapsed);
    printf("  • Time per operation: %.3f ms\n", 
           (double)elapsed / (NUM_THREADS * ITERATIONS));
    printf("  • Status: %s\n\n", 
           (shared_counter == NUM_THREADS * ITERATIONS) ? "✓ PASS" : "✗ FAIL");
    
    binary_stats.total_time_ms = elapsed;
    binary_stats.operations = NUM_THREADS * ITERATIONS;
    
    sem_destroy(&binary_sem);
}

/* ============================================================ */
/*        TEST 2: COUNTING SEMAPHORE (Resource Management)     */
/* ============================================================ */

/**
 * Counting semaphore test function
 * Simulates resource allocation and deallocation
 * Allows up to RESOURCE_COUNT threads to access resource simultaneously
 */
void* test_counting_semaphore(void* arg) {
    int thread_id = *(int*)arg;
    
    for (int i = 0; i < ITERATIONS; i++) {
        /* Wait: Acquire a resource (decrement semaphore) */
        sem_wait(&counting_sem);
        
        /* CRITICAL SECTION: Using one of N resources */
        /* Simulate resource usage */
        usleep(1);  /* Simulate some work */
        shared_counter++;
        
        /* Post: Release the resource (increment semaphore) */
        sem_post(&counting_sem);
    }
    
    free(arg);
    pthread_exit(NULL);
}

/**
 * Run counting semaphore test
 */
void run_counting_semaphore_test() {
    printf("════════════════════════════════════════════════════════\n");
    printf("TEST 2: Counting Semaphore (Resource Management)\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("Counting Semaphore Characteristics:\n");
    printf("  • Value: 0 or greater\n");
    printf("  • Usage: Track multiple resources\n");
    printf("  • Use Case: Resource pools (e.g., %d database connections)\n", RESOURCE_COUNT);
    printf("  • Benefit: Allows controlled concurrent access\n\n");
    
    shared_counter = 0;
    
    /* Initialize counting semaphore with RESOURCE_COUNT available resources */
    if (sem_init(&counting_sem, 0, RESOURCE_COUNT) != 0) {
        perror("sem_init(counting) failed");
        exit(EXIT_FAILURE);
    }
    
    printf("Resource Management Model:\n");
    printf("  • Total resources: %d\n", RESOURCE_COUNT);
    printf("  • Requesting threads: %d\n", NUM_THREADS);
    printf("  • Max concurrent access: %d threads\n", RESOURCE_COUNT);
    printf("  • Waiting mechanism: Automatic semaphore blocking\n\n");
    
    pthread_t threads[NUM_THREADS];
    long start_time = get_time_ms();
    
    /* Create threads */
    for (int i = 0; i < NUM_THREADS; i++) {
        int* id = (int*)malloc(sizeof(int));
        *id = i;
        if (pthread_create(&threads[i], NULL, test_counting_semaphore, (void*)id) != 0) {
            perror("pthread_create failed");
            exit(EXIT_FAILURE);
        }
    }
    
    /* Wait for all threads */
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    
    long end_time = get_time_ms();
    long elapsed = end_time - start_time;
    
    printf("Results:\n");
    printf("  • Final counter value: %d (expected: %d)\n", 
           shared_counter, NUM_THREADS * ITERATIONS);
    printf("  • Execution time: %ld ms\n", elapsed);
    printf("  • Time per operation: %.3f ms\n", 
           (double)elapsed / (NUM_THREADS * ITERATIONS));
    printf("  • Status: %s\n\n", 
           (shared_counter == NUM_THREADS * ITERATIONS) ? "✓ PASS" : "✗ FAIL");
    
    counting_stats.total_time_ms = elapsed;
    counting_stats.operations = NUM_THREADS * ITERATIONS;
    
    sem_destroy(&counting_sem);
}

/* ============================================================ */
/*              TEST 3: MUTEX LOCK (for comparison)             */
/* ============================================================ */

/**
 * Mutex lock test function
 * Uses traditional pthread_mutex for comparison
 */
void* test_mutex_lock(void* arg) {
    int thread_id = *(int*)arg;
    
    for (int i = 0; i < ITERATIONS; i++) {
        /* Lock: Acquire the mutex */
        pthread_mutex_lock(&mutex_lock);
        
        /* CRITICAL SECTION: Simulate some work */
        shared_counter++;
        int temp = shared_counter;
        /* Intentional work */
        for (int j = 0; j < 10; j++) temp = temp * 2;
        
        /* Unlock: Release the mutex */
        pthread_mutex_unlock(&mutex_lock);
    }
    
    free(arg);
    pthread_exit(NULL);
}

/**
 * Run mutex lock test
 */
void run_mutex_lock_test() {
    printf("════════════════════════════════════════════════════════\n");
    printf("TEST 3: Pthread Mutex Lock (for Comparison)\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("Mutex Lock Characteristics:\n");
    printf("  • Purpose: Mutual exclusion only\n");
    printf("  • Performance: Generally fastest\n");
    printf("  • Simplicity: Easier to understand and use\n");
    printf("  • Limitation: Cannot track multiple resources\n\n");
    
    shared_counter = 0;
    
    /* Initialize mutex */
    if (pthread_mutex_init(&mutex_lock, NULL) != 0) {
        perror("pthread_mutex_init failed");
        exit(EXIT_FAILURE);
    }
    
    pthread_t threads[NUM_THREADS];
    long start_time = get_time_ms();
    
    /* Create threads */
    for (int i = 0; i < NUM_THREADS; i++) {
        int* id = (int*)malloc(sizeof(int));
        *id = i;
        if (pthread_create(&threads[i], NULL, test_mutex_lock, (void*)id) != 0) {
            perror("pthread_create failed");
            exit(EXIT_FAILURE);
        }
    }
    
    /* Wait for all threads */
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }
    
    long end_time = get_time_ms();
    long elapsed = end_time - start_time;
    
    printf("Results:\n");
    printf("  • Final counter value: %d (expected: %d)\n", 
           shared_counter, NUM_THREADS * ITERATIONS);
    printf("  • Execution time: %ld ms\n", elapsed);
    printf("  • Time per operation: %.3f ms\n", 
           (double)elapsed / (NUM_THREADS * ITERATIONS));
    printf("  • Status: %s\n\n", 
           (shared_counter == NUM_THREADS * ITERATIONS) ? "✓ PASS" : "✗ FAIL");
    
    mutex_stats.total_time_ms = elapsed;
    mutex_stats.operations = NUM_THREADS * ITERATIONS;
    
    pthread_mutex_destroy(&mutex_lock);
}

/**
 * Display comparison analysis
 */
void display_comparison_analysis() {
    printf("════════════════════════════════════════════════════════\n");
    printf("COMPARISON ANALYSIS\n");
    printf("════════════════════════════════════════════════════════\n\n");
    
    printf("Performance Comparison:\n");
    printf("┌─────────────────────┬──────────────┬──────────────┐\n");
    printf("│ Mechanism           │ Total Time   │ Per-Op Time  │\n");
    printf("├─────────────────────┼──────────────┼──────────────┤\n");
    printf("│ Binary Semaphore    │ %5ld ms     │ %.4f ms      │\n", 
           binary_stats.total_time_ms, 
           (double)binary_stats.total_time_ms / binary_stats.operations);
    printf("│ Counting Semaphore  │ %5ld ms     │ %.4f ms      │\n", 
           counting_stats.total_time_ms, 
           (double)counting_stats.total_time_ms / counting_stats.operations);
    printf("│ Pthread Mutex       │ %5ld ms     │ %.4f ms      │\n", 
           mutex_stats.total_time_ms, 
           (double)mutex_stats.total_time_ms / mutex_stats.operations);
    printf("└─────────────────────┴──────────────┴──────────────┘\n\n");
    
    /* Calculate relative performance */
    long fastest = mutex_stats.total_time_ms;
    printf("Relative Performance (Mutex = 1.0x):\n");
    printf("  • Mutex Lock:       %.2fx\n", 
           (double)mutex_stats.total_time_ms / fastest);
    printf("  • Binary Semaphore: %.2fx\n", 
           (double)binary_stats.total_time_ms / fastest);
    printf("  • Counting Semaphore: %.2fx\n\n", 
           (double)counting_stats.total_time_ms / fastest);
}

/**
 * Display comparison table
 */
void display_comparison_table() {
    printf("════════════════════════════════════════════════════════\n");
    printf("MECHANISM COMPARISON TABLE\n");
    printf("════════════════════════════════════════════════════════\n\n");
    
    printf("┌─────────────────────┬──────────┬──────────┬─────────┐\n");
    printf("│ Feature             │ Mutex    │ Binary   │ Count   │\n");
    printf("│                     │ Lock     │ Semaphor │ Semaphor│\n");
    printf("├─────────────────────┼──────────┼──────────┼─────────┤\n");
    printf("│ Mutual Exclusion    │ ✓ YES    │ ✓ YES    │ ✓ YES   │\n");
    printf("│ Resource Tracking   │ ✗ NO     │ ✗ NO     │ ✓ YES   │\n");
    printf("│ Multiple Resources  │ ✗ NO     │ ✗ NO     │ ✓ YES   │\n");
    printf("│ Performance         │ ✓ BEST   │ OK       │ OK      │\n");
    printf("│ Simplicity          │ ✓ BEST   │ GOOD     │ GOOD    │\n");
    printf("│ Portability         │ ✓ YES    │ POSIX    │ POSIX   │\n");
    printf("└─────────────────────┴──────────┴──────────┴─────────┘\n\n");
}

/**
 * Display use case recommendations
 */
void display_use_cases() {
    printf("════════════════════════════════════════════════════════\n");
    printf("WHEN TO USE EACH MECHANISM\n");
    printf("════════════════════════════════════════════════════════\n\n");
    
    printf("USE PTHREAD_MUTEX WHEN:\n");
    printf("  ✓ Simple mutual exclusion is needed\n");
    printf("  ✓ Performance is critical\n");
    printf("  ✓ Maximum portability required\n");
    printf("  ✓ Protecting a single resource\n");
    printf("  ✓ Example: Database connection lock\n\n");
    
    printf("USE BINARY SEMAPHORE WHEN:\n");
    printf("  ✓ Need semaphore-style interface\n");
    printf("  ✓ Mutual exclusion is required\n");
    printf("  ✓ Want semaphore consistency with counting sems\n");
    printf("  ✓ Comfortable with POSIX semantics\n");
    printf("  ✓ Example: Alternative to mutex locks\n\n");
    
    printf("USE COUNTING SEMAPHORE WHEN:\n");
    printf("  ✓ Managing multiple identical resources\n");
    printf("  ✓ Need resource pooling (e.g., 5 printers)\n");
    printf("  ✓ Track limited resources elegantly\n");
    printf("  ✓ Producer-Consumer style problems\n");
    printf("  ✓ Example: Connection pool (5 connections)\n");
    printf("  ✓ Example: Thread pool (10 worker threads)\n\n");
}

/**
 * Main function
 */
int main() {
    display_header();
    
    /* Run all three tests */
    run_binary_semaphore_test();
    run_counting_semaphore_test();
    run_mutex_lock_test();
    
    /* Display analysis */
    display_comparison_analysis();
    display_comparison_table();
    display_use_cases();
    
    printf("════════════════════════════════════════════════════════\n");
    printf("KEY LEARNINGS\n");
    printf("════════════════════════════════════════════════════════\n");
    printf("1. Semaphores: Counting integers with atomic operations\n");
    printf("2. Binary Semaphore: 0 or 1 for mutual exclusion\n");
    printf("3. Counting Semaphore: Track N identical resources\n");
    printf("4. Mutex: Simpler, faster for binary exclusion\n");
    printf("5. Semaphores: More flexible for resource management\n");
    printf("6. Choice depends on use case, not just performance\n");
    printf("════════════════════════════════════════════════════════\n\n");
    
    return EXIT_SUCCESS;
}
