#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#define MEMORY_SIZE 1024
#define MAX_PROCESSES 16
#define TIME_QUANTUM 5
#define MAX_IO_DEVICES 4

char memory[MEMORY_SIZE];
int free_memory_head = 0;

typedef enum
{
    NEW,
    READY,
    RUNNING,
    WAITING,
    TERMINATED
} ProcessState;

typedef struct
{
    int pid;
    ProcessState state;
    int program_counter;
    int memory_start;
    int memory_size;
    int burst_time;
    int remaining_time;
    int io_burst;
    int io_device_id;
} PCB;

PCB process_table[MAX_PROCESSES];
int process_count = 0;
int current_process_index = -1;
int tick_count = 0;

int ready_queue[MAX_PROCESSES];
int ready_queue_head = 0;
int ready_queue_tail = 0;

typedef struct
{
    int pid;
    int waiting_until;
} IODevice;

IODevice io_devices[MAX_IO_DEVICES];

int allocate_memory(int size)
{
    if (free_memory_head + size > MEMORY_SIZE)
    {
        return -1;
    }
    int start_address = free_memory_head;
    free_memory_head += size;
    return start_address;
}

int create_process(int burst_time, int mem_size)
{
    if (process_count >= MAX_PROCESSES)
    {
        printf("Error: Max processes reached.\n");
        return -1;
    }
    int memory_start = allocate_memory(mem_size);
    if (memory_start == -1)
    {
        printf("Error: Not enough memory for new process.\n");
        return -1;
    }

    PCB *new_pcb = &process_table[process_count];
    new_pcb->pid = process_count;
    new_pcb->state = NEW;
    new_pcb->program_counter = 0;
    new_pcb->memory_start = memory_start;
    new_pcb->memory_size = mem_size;
    new_pcb->burst_time = burst_time;
    new_pcb->remaining_time = burst_time;
    new_pcb->io_burst = 0;
    new_pcb->io_device_id = -1;

    process_count++;
    return new_pcb->pid;
}

void add_to_ready_queue(int pid)
{
    if (ready_queue_tail >= MAX_PROCESSES)
    {
        printf("Error: Ready queue is full.\n");
        return;
    }
    ready_queue[ready_queue_tail++] = pid;
    process_table[pid].state = READY;
}

int get_next_process()
{
    if (ready_queue_head == ready_queue_tail)
    {
        return -1;
    }
    int pid = ready_queue[ready_queue_head++];
    if (ready_queue_head >= MAX_PROCESSES)
    {
        ready_queue_head = 0;
    }
    return pid;
}

void timer_interrupt()
{
    if (current_process_index != -1 && process_table[current_process_index].state == RUNNING)
    {
        int elapsed_ticks = tick_count - process_table[current_process_index].program_counter;
        if (elapsed_ticks >= TIME_QUANTUM)
        {
            printf("PID %d interrupted. Remaining time: %d\n", process_table[current_process_index].pid, process_table[current_process_index].remaining_time);
            process_table[current_process_index].state = READY;
            add_to_ready_queue(process_table[current_process_index].pid);
            current_process_index = -1;
        }
    }
}

void io_interrupt()
{
    for (int i = 0; i < MAX_IO_DEVICES; i++)
    {
        if (io_devices[i].pid != -1 && tick_count >= io_devices[i].waiting_until)
        {
            printf("I/O for PID %d on device %d finished.\n", io_devices[i].pid, i);
            add_to_ready_queue(io_devices[i].pid);
            io_devices[i].pid = -1;
        }
    }
}

void kernel_loop(int num_ticks)
{
    while (tick_count < num_ticks)
    {
        printf("\n--- Tick %d ---\n", tick_count);
        timer_interrupt();
        io_interrupt();

        if (current_process_index == -1)
        {
            int next_pid = get_next_process();
            if (next_pid != -1)
            {
                current_process_index = next_pid;
                process_table[current_process_index].state = RUNNING;
                process_table[current_process_index].program_counter = tick_count;
                printf("PID %d is now RUNNING.\n", process_table[current_process_index].pid);
            }
            else
            {
                printf("schedular proecssing not found!.\n");
            }
        }

        if (current_process_index != -1)
        {
            PCB *current_pcb = &process_table[current_process_index];
            current_pcb->remaining_time--;
            printf("PID %d executing. Remaining time: %d\n", current_pcb->pid, current_pcb->remaining_time);

            if (current_pcb->remaining_time <= 0)
            {
                printf("PID %d finished.\n", current_pcb->pid);
                current_pcb->state = TERMINATED;
                current_process_index = -1;
            }
            else if (current_pcb->remaining_time % 10 == 0)
            {
                int device_id = current_pcb->pid % MAX_IO_DEVICES;
                if (io_devices[device_id].pid == -1)
                {
                    printf("PID %d requesting I/O on device %d.\n", current_pcb->pid, device_id);
                    current_pcb->state = WAITING;
                    io_devices[device_id].pid = current_pcb->pid;
                    io_devices[device_id].waiting_until = tick_count + (rand() % 5 + 3);
                    current_process_index = -1;
                }
            }
        }
        tick_count++;
        usleep(100000);
    }
}

int main()
{
    srand(time(NULL));

    for (int i = 0; i < MAX_IO_DEVICES; i++)
    {
        io_devices[i].pid = -1;
    }

    printf("Starting Mini Kernel simulation.\n");

    int pid1 = create_process(25, 100);
    int pid2 = create_process(15, 80);
    int pid3 = create_process(30, 150);
    int pid4 = create_process(20, 90);
    int pid5 = create_process(25, 110);
    int pid6 = create_process(18, 70);
    int pid7 = create_process(28, 120);

    if (pid1 != -1)
        add_to_ready_queue(pid1);
    if (pid2 != -1)
        add_to_ready_queue(pid2);
    if (pid3 != -1)
        add_to_ready_queue(pid3);
    if (pid4 != -1)
        add_to_ready_queue(pid4);
    if (pid5 != -1)
        add_to_ready_queue(pid5);
    if (pid6 != -1)
        add_to_ready_queue(pid6);
    if (pid7 != -1)
        add_to_ready_queue(pid7);

    kernel_loop(60);

    printf("\nMini Kernel simulation finished.\n");
    return 0;
}
