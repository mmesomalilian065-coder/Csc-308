# Practical Session 2: Producer-Consumer Simulation

## 📌 Objective

Implement the **Producer-Consumer problem** using POSIX semaphores to demonstrate thread coordination, buffer management, and synchronization in a classic operating systems scenario.

## 🎯 Learning Outcomes

After completing this session, you will understand:
- The Producer-Consumer problem and its significance
- How **semaphores** coordinate thread activities
- Difference between **counting** and **binary** semaphores
- Critical sections and mutual exclusion
- Circular buffer implementation
- Real-world applications of synchronization

## 📋 Practical Steps

1. **Create a circular buffer** → Fixed-size shared resource (5 items)
2. **Create producer threads** → Generate items and add to buffer
3. **Create consumer threads** → Remove items from buffer
4. **Use semaphores for synchronization**:
   - `empty`: Tracks available slots (producers wait when full)
   - `full`: Tracks filled slots (consumers wait when empty)
   - `mutex`: Protects critical section
5. **Observe coordination** → Threads automatically synchronize

## 💻 Compilation & Execution

### Quick Start
```bash
# Navigate to the session directory
cd practical-session-2-producer-consumer

# Compile
make

# Run
./producer_consumer

# Clean up
make clean
```

### Manual Compilation
```bash
gcc -Wall -Wextra -g -std=c99 -o producer_consumer producer_consumer.c -lpthread
```

## 📊 Expected Output

```
╔════════════════════════════════════════════════════════╗
║  Practical Session 2: Producer-Consumer Simulation    ║
║     Using POSIX Semaphores for Synchronization        ║
╚════════════════════════════════════════════════════════╝

Objective:
  Implement the Producer-Consumer problem using semaphores
  to demonstrate thread synchronization and coordination.

Configuration:
  • Buffer Size: 5 items
  • Total Items to Produce/Consume: 20
  • Number of Producers: 2
  • Number of Consumers: 2

Semaphores Used:
  • empty: Counts empty slots (initial = 5)
  • full:  Counts full slots (initial = 0)
  • mutex: Binary mutex for critical section protection

Output Format:
  [Actor] [Action] [Item ID]
  [Buffer State] shows current items in buffer

════════════════════════════════════════════════════════
SIMULATION START
════════════════════════════════════════════════════════

Producer 0: Produced item 0
    [Buffer State: 1/5 items] [Items: 0]
Producer 1: Produced item 1000
    [Buffer State: 2/5 items] [Items: 0, 1000]
Consumer 0: Consumed item 0
    [Buffer State: 1/5 items] [Items: 1000]
Consumer 1: Consumed item 1000
    [Buffer State: 0/5 items] [Items: empty]
Producer 0: Produced item 1
    [Buffer State: 1/5 items] [Items: 1]
...
(Output continues with producers and consumers alternating)
...
Producer 0: Finished
Producer 1: Finished
Consumer 0: Finished
Consumer 1: Finished

════════════════════════════════════════════════════════
SIMULATION COMPLETE
════════════════════════════════════════════════════════
Final Statistics:
  • Total Items Produced: 20
  • Total Items Consumed: 20
  • Buffer Balance: 0 items (should be 0 for balance)
  • Test Result: ✓ PASSED - Perfect synchronization

Key Observations:
  1. Buffer never exceeded capacity (5 items)
  2. Consumers never consumed from empty buffer
  3. All produced items were consumed (Balance = 0)
  4. Producers waited when buffer was full
  5. Consumers waited when buffer was empty
════════════════════════════════════════════════════════
```

## 🔑 Key Functions Explained

### Semaphore Functions

#### `sem_init()`
```c
int sem_init(sem_t *sem, int pshared, unsigned int value);
```
- **Purpose**: Initialize a semaphore
- **Parameters**:
  - `sem`: Pointer to semaphore
  - `pshared`: 0 for thread-based, 1 for process-based
  - `value`: Initial counter value
- **Example**:
  ```c
  sem_t empty;
  sem_init(&empty, 0, BUFFER_SIZE);  /* Initialize with 5 */
  ```

#### `sem_wait()`
```c
int sem_wait(sem_t *sem);
```
- **Purpose**: Decrement semaphore, block if zero
- **Behavior**:
  - If semaphore > 0: Decrement and continue
  - If semaphore = 0: Block until another thread calls sem_post
- **Example**:
  ```c
  sem_wait(&empty);  /* Wait for empty slot */
  /* Insert item */
  ```

#### `sem_post()`
```c
int sem_post(sem_t *sem);
```
- **Purpose**: Increment semaphore and wake waiting threads
- **Example**:
  ```c
  /* Item consumed */
  sem_post(&empty);  /* Signal empty slot */
  ```

#### `sem_destroy()`
```c
int sem_destroy(sem_t *sem);
```
- **Purpose**: Destroy semaphore and free resources
- **Example**:
  ```c
  sem_destroy(&empty);
  ```

### Buffer Operations

#### `buffer_insert()`
Adds item to circular buffer rear position

#### `buffer_remove()`
Removes item from circular buffer front position

#### `display_buffer_state()`
Shows current buffer contents for visualization

## 🧠 Concepts Explained

### The Producer-Consumer Problem

A classical synchronization problem where:
- **Producers** generate data items and insert into a bounded buffer
- **Consumers** remove items from the buffer and process them
- **Constraints**:
  - Buffer has fixed capacity
  - Producers must wait if buffer is full
  - Consumers must wait if buffer is empty

### Counting vs Binary Semaphores

| Type | Purpose | Initial Value | Use Case |
|------|---------|---------------|----------|
| **Counting** | Track resource count | > 1 | Multiple resources (buffer slots) |
| **Binary** | Mutual exclusion | 0 or 1 | Critical section protection |

### Circular Buffer

A fixed-size buffer that wraps around:
```
Initial: front=0, rear=-1, count=0
┌───┬───┬───┬───┬───┐
│   │   │   │   │   │  (empty)
└───┴───┴───┴───┴───┘

After 3 insertions: front=0, rear=2, count=3
┌───┬───┬───┬───┬───┐
│ A │ B │ C │   │   │
└───┴───┴───┴───┴───┘

After 2 removals: front=2, rear=2, count=1
┌───┬───┬───┬───┬───┐
│   │   │ C │   │   │
└───┴───┴───┴───┴───┘

After wraparound: front=3, rear=0, count=2
┌───┬───┬───┬───┬───┐
│ D │   │ C │ E │   │
└───┴───┴───┴───┴───┘
     rear         front
```

### Synchronization Flow

```
PRODUCER                           BUFFER                         CONSUMER
   │                                 │                               │
   │──────────── sem_wait(&empty) ──► Empty slot available?         │
   │                                 │                               │
   │──── pthread_mutex_lock() ─────► Acquire lock                   │
   │                                 │                               │
   │──── INSERT ITEM ───────────────► [A]                          │
   │                                 │                               │
   │── pthread_mutex_unlock() ──────► Release lock                  │
   │                                 │                               │
   │────── sem_post(&full) ─────────► Item available! ──────────────►
   │                                 │         sem_wait(&full)       │
   │                                 │                    ───────────►
   │                                 │         pthread_mutex_lock()
   │                                 │         CONSUME ITEM
   │                                 │         pthread_mutex_unlock()
   │                                 │         sem_post(&empty)
```

## 📈 Program Configuration

You can modify these constants to experiment:

```c
#define BUFFER_SIZE 5           /* Increase/decrease buffer capacity */
#define NUM_ITEMS 20            /* Total items to produce/consume */
#define NUM_PRODUCERS 2         /* Number of producer threads */
#define NUM_CONSUMERS 2         /* Number of consumer threads */
```

### Experiment Ideas:

**1. More Producers than Consumers:**
```c
#define NUM_PRODUCERS 5
#define NUM_CONSUMERS 2
```
Result: Producers often wait for buffer to empty

**2. Smaller Buffer:**
```c
#define BUFFER_SIZE 2
```
Result: More frequent waiting and blocking

**3. More Consumers than Producers:**
```c
#define NUM_PRODUCERS 1
#define NUM_CONSUMERS 4
```
Result: Consumers often wait for items

## 🐛 Troubleshooting

### Compilation Error: "undefined reference to `sem_..."
**Cause**: Semaphore library not linked
**Solution**: Ensure `-lpthread` flag is used:
```bash
gcc -o producer_consumer producer_consumer.c -lpthread
```

### Program Hangs/Deadlock
**Cause**: Incorrect semaphore initialization or logic
**Solution**: 
- Check `sem_init()` values
- Verify wait/post pairs match
- Ensure mutex lock/unlock are paired

### Segmentation Fault
**Cause**: Buffer index out of bounds
**Solution**: Review circular buffer modulo arithmetic:
```c
buffer.rear = (buffer.rear + 1) % BUFFER_SIZE;
```

## 📊 Analysis Questions

1. **Why do we need the "empty" semaphore?**
   - Answer: Prevents buffer overflow when producers add items faster than consumers remove them

2. **Why do we need the "full" semaphore?**
   - Answer: Prevents consumers from accessing empty buffer

3. **Why use mutex along with semaphores?**
   - Answer: Semaphores coordinate, but mutex protects buffer operations from race conditions

4. **What happens if buffer size = 1?**
   - Answer: Producers and consumers must strictly alternate; maximum parallelism is reduced

5. **Can we use only semaphores without mutex?**
   - Answer: Theoretically yes, but mutex simplifies critical section protection

## 📚 Real-World Applications

1. **Web Servers** → Request queue (buffer) with worker threads (consumers)
2. **Database Systems** → Connection pools with query producers/consumers
3. **Image Processing** → Pipeline with reading (producer) and processing (consumer) stages
4. **I/O Operations** → Disk read buffer with OS and application processes
5. **Network Applications** → Packet buffers in network stacks

## 🎓 Key Takeaways

1. **Semaphores** efficiently synchronize multiple threads accessing resources
2. **Counting semaphores** track multiple resources (buffer slots)
3. **Binary semaphores** provide mutual exclusion like mutexes
4. **Critical sections** must be protected to prevent data corruption
5. **Circular buffers** efficiently use fixed memory in producer-consumer patterns

## 🏁 Success Criteria

Your implementation is correct when:
- ✓ All items are produced and consumed
- ✓ Buffer never exceeds capacity
- ✓ No items are lost or duplicated
- ✓ No deadlocks occur
- ✓ Final buffer state is empty

---

**Session Level**: Intermediate  
**Duration**: 45-60 minutes  
**Prerequisites**: Understanding of threads and basic semaphore concepts  
**Status**: ✅ Complete and tested
