# RTOS Sandbox Examples

This repository contains a collection of developed FreeRTOS trial examples demonstrating various Inter-Process Communication (IPC), synchronization mechanisms, and architectural patterns. The examples progress from basic signaling to complex state machine simulations. Examples showcases different conceptual design patterns and potential drawbacks and tradeoffs.



## Examples Overview

### 1. Priority-based Preemption
**File:** `freertos_prod_many_cons.c`
*   **Mechanism:** Binary Semaphore + Queue.
*   **Scenario:** One producer, two consumers (High Priority and Low Priority) waiting on the same semaphore.
*   **Key Concept:** Demonstrates **Scheduler Determinism**. When the semaphore is released, the scheduler *guarantees* the highest priority waiting task is unblocked. The Low Priority consumer is effectively starved, proving that priority settings strictly dictate execution flow.

### 2. Direct Task Notifications
**File:** `freertos_prod_cons_notify_flag.c`
*   **Mechanism:** Task Notifications (`osThreadFlagsSet` / `osThreadFlagsWait`).
*   **Scenario:** Standard Producer-Consumer.
*   **Key Concept:** Demonstrates the **most memory-efficient** signaling method. Unlike queues or semaphores which require separate kernel objects and RAM, notifications update the Task Control Block (TCB) directly. This is the preferred method when the producer knows the specific identity of the consumer.

### 3. Shared Memory & Event Groups
**File:** `freertos_prod_many_cons_gvar.c`
*   **Mechanism:** Global Variable + Event Flags (`osEventFlagsSet`) + Mutex.
*   **Scenario:** Producer updates a global variable and broadcasts an event flag. Access to the global is protected by a mutex to prevent race conditions.
*   **Key Concept:** Demonstrates **thread-safe shared memory**. While Event Flags handle the broadcast notification, the Mutex ensures data integrity, preventing consumers from reading a partially updated or stale value. This is a critical pattern for safe multi-task data sharing.


### 4. Decoupled Signaling
**File:** `freertos_prod_cons_event_notify.c`
*   **Mechanism:** Queue + Event Flags.
*   **Scenario:** Producer puts data in a Queue but signals availability via an Event Group.
*   **Key Concept:** Demonstrates **Decoupling**. The producer signals that "Event X happened" without needing to know the consumer's specific ID (unlike Task Notifications), while still passing data safely via a Queue.

### 5. Resource Counting (One-at-a-Time)
**File:** `freertos_prod_cons_one_at_time.c`
*   **Mechanism:** Counting Semaphore + Queue.
*   **Scenario:** Semaphore count tracks queue depth. Consumer processes exactly one item per wake-up.
*   **Key Concept:** Standard **Counting Semaphore** usage. The semaphore token count mirrors the number of items in the buffer, ensuring the consumer sleeps exactly when the buffer is empty and wakes only when work is available.In hard real-time systems, batch size is often capped to maintain scheduling guarantees.
*   **Pros:**
    *   **Low Latency:** Immediate processing of high-priority events.
    *   **Simplicity:** Easy to reason about `Wait -> Get -> Process` logic.
    *   **Fairness:** Frequent blocking allows the scheduler to run other tasks.
*   **Cons:**
    *   **High Overhead:** Context switching occurs for every single item.
    *   **Inefficient for Bursts:** Heavy CPU load during data bursts due to wake/sleep cycles.

### 6. Batch Processing
**File:** `freertos_prod_cons_batch.c`
*   **Mechanism:** Counting Semaphore + Queue (Batch Logic).
*   **Scenario:** Consumer wakes up once and drains the entire queue in a loop before sleeping again.
*   **Key Concept:** **Efficiency & Burst Processing**. Reduces RTOS Context Switching overhead by processing all available data in a tight loop (`do-while`) rather than sleeping/waking for every single byte. Ideal for high-throughput interfaces like UART or Ethernet.
*   **Pros:**
    *   **High Throughput:** Minimizes context switching overhead.
    *   **Efficiency:** Ideal for draining DMA buffers or handling network packets.
    *   **Amortized Cost:** Setup/teardown costs are paid once per batch.
*   **Cons:**
    *   **Variable Latency:** Items arriving late in a batch wait for the whole batch.
    *   **Starvation Risk:** If the batch loop does not yield or limit iterations, lower-priority tasks may experience starvation.
    *   **Complexity:** Logic is slightly more complex (non-blocking acquires).

### Comparison: One-at-a-Time vs. Batch
To understand when to use which, consider the **"Taxi vs. Bus" Analogy**:
*   **One-at-a-Time is like a Taxi:** It picks up one passenger and leaves immediately. It is the fastest way for that specific person to get to their destination, but it is very expensive (high fuel/CPU cost) if you have to transport 1,000 people.
*   **Batch Processing is like a Bus:** It waits for a group of people or a specific schedule. It moves 1,000 people much more efficiently (less fuel/CPU per person), but the first person who got on the bus has to wait for the others before moving.

| Feature | One-at-a-Time | Batch Processing |
| :--- | :--- | :--- |
| **Best For** | **Control Systems:** Motor control loops, emergency stops, user interface buttons. | **Data Pipes:** UART/USB/Ethernet drivers, audio streaming, logging to SD cards. |
| **Worst For** | **High Speed Data:** Trying to process 10Mbps Ethernet packet-by-packet will crash the CPU with context switching overhead. | **Real-Time Control:** You cannot batch PID loop calculations; the delay would cause the motor to become unstable. |

## Common Components

All examples utilize a common set of RTOS primitives for support:
*   **ConsoleMutex:** A Recursive Mutex used to ensure `printf` debugging is thread-safe and output doesn't get interleaved.
*   **Queues:** Used for passing data (uint32_t counters or Command structs) between tasks.

*   **Sample Output:**
    ```diff
      Producer: Updating shared data to 72 and notifying consumers.
    + HighPrioConsumer: Woke up! Getting data...
    + HighPrioConsumer: Successfully received value 72.
    - LowPrioConsumer: Woke up! Getting data...
    - LowPrioConsumer: Successfully received value 72.
      Producer: Updating shared data to 73 and notifying consumers.
    + HighPrioConsumer: Woke up! Getting data...
    + HighPrioConsumer: Successfully received value 73.
    - LowPrioConsumer: Woke up! Getting data...
    - LowPrioConsumer: Successfully received value 73.
      Producer: Updating shared data to 74 and notifying consumers.
    + HighPrioConsumer: Woke up! Getting data...
    + HighPrioConsumer: Successfully received value 74.
    - LowPrioConsumer: Woke up! Getting data...
    - LowPrioConsumer: Successfully received value 74.
    ```

To run these examples successfully, your FreeRTOS configuration (`FreeRTOSConfig.h`) and project setup must meet the following criteria:

1.  **CMSIS-OS V2:** The code uses the CMSIS-OS2 abstraction layer (`cmsis_os.h`), not native FreeRTOS API calls. Ensure your middleware includes this wrapper.
2.  **Recursive Mutexes:** The `ConsoleMutex` uses `osMutexRecursive`. Ensure `configUSE_RECURSIVE_MUTEXES` is set to `1`.
3.  **Printf Redirection:** The `console_print` function relies on standard `vprintf`. You must implement the low-level `_write` (or equivalent) function to redirect stdout to your UART peripheral.

## How to Use

These files are designed to be swapped into the main source directory of an STM32CubeIDE project (or similar CMSIS-OS V2 environment).

1.  Select the scenario you wish to test.
2.  Copy the content of that file into your active `freertos.c`.
3.  Compile and Flash.
4.  Open a Serial Terminal to observe the task interactions.

## Disclaimer

The code in this repository is provided for educational and demonstration purposes only. It is intended to illustrate various software concepts and is not intended for use in production environments.

This software is provided "AS IS", without warranty of any kind, express or implied, including but not limited to the warranties of merchantability, fitness for a particular purpose and noninfringement. In no event shall the authors be liable for any claim, damages or other liability, arising from, out of or in connection with the software or the use or other dealings in the software.
