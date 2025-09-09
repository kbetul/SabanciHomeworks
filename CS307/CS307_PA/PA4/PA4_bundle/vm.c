#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vm_dbg.h"

#define NOPS (16)

#define OPC(i) ((i) >> 12)
#define DR(i) (((i) >> 9) & 0x7)
#define SR1(i) (((i) >> 6) & 0x7)
#define SR2(i) ((i) & 0x7)
#define FIMM(i) ((i >> 5) & 01)
#define IMM(i) ((i) & 0x1F)
#define SEXTIMM(i) sext(IMM(i), 5)
#define FCND(i) (((i) >> 9) & 0x7)
#define POFF(i) sext((i) & 0x3F, 6)
#define POFF9(i) sext((i) & 0x1FF, 9)
#define POFF11(i) sext((i) & 0x7FF, 11)
#define FL(i) (((i) >> 11) & 1)
#define BR(i) (((i) >> 6) & 0x7)
#define TRP(i) ((i) & 0xFF)

/* New OS declarations */

// OS bookkeeping constants
#define PAGE_SIZE       (4096)  // Page size in bytes
#define OS_MEM_SIZE     (2)     // OS Region size. Also the start of the page tables' page
#define Cur_Proc_ID     (0)     // id of the current process
#define Proc_Count      (1)     // total number of processes, including ones that finished executing.
#define OS_STATUS       (2)     // Bit 0 shows whether the PCB list is full or not
#define OS_FREE_BITMAP  (3)     // Bitmap for free pages

// Process list and PCB related constants
#define PCB_SIZE  (3)  // Number of fields in a PCB
#define PID_PCB   (0)  // Holds the pid for a process
#define PC_PCB    (1)  // Value of the program counter for the process
#define PTBR_PCB  (2)  // Page table base register for the process

#define CODE_SIZE       (2)  // Number of pages for the code segment
#define HEAP_INIT_SIZE  (2)  // Number of pages for the heap segment initially

bool running = true;

typedef void (*op_ex_f)(uint16_t i);
typedef void (*trp_ex_f)();

enum { trp_offset = 0x20 };
enum regist { R0 = 0, R1, R2, R3, R4, R5, R6, R7, RPC, RCND, PTBR, RCNT };
enum flags { FP = 1 << 0, FZ = 1 << 1, FN = 1 << 2 };

uint16_t mem[UINT16_MAX] = {0};
uint16_t reg[RCNT] = {0};
uint16_t PC_START = 0x3000;

void initOS();
int createProc(char *fname, char *hname);
void loadProc(uint16_t pid);
uint16_t allocMem(uint16_t ptbr, uint16_t vpn, uint16_t read, uint16_t write);  // Can use 'bool' instead
int freeMem(uint16_t ptr, uint16_t ptbr);
static inline uint16_t mr(uint16_t address);
static inline void mw(uint16_t address, uint16_t val);
static inline void tbrk();
static inline void thalt();
static inline void tyld();
static inline void trap(uint16_t i);

static inline uint16_t sext(uint16_t n, int b) { return ((n >> (b - 1)) & 1) ? (n | (0xFFFF << b)) : n; }
static inline void uf(enum regist r) {
    if (reg[r] == 0)
        reg[RCND] = FZ;
    else if (reg[r] >> 15)
        reg[RCND] = FN;
    else
        reg[RCND] = FP;
}
static inline void add(uint16_t i)  { reg[DR(i)] = reg[SR1(i)] + (FIMM(i) ? SEXTIMM(i) : reg[SR2(i)]); uf(DR(i)); }
static inline void and(uint16_t i)  { reg[DR(i)] = reg[SR1(i)] & (FIMM(i) ? SEXTIMM(i) : reg[SR2(i)]); uf(DR(i)); }
static inline void ldi(uint16_t i)  { reg[DR(i)] = mr(mr(reg[RPC]+POFF9(i))); uf(DR(i)); }
static inline void not(uint16_t i)  { reg[DR(i)]=~reg[SR1(i)]; uf(DR(i)); }
static inline void br(uint16_t i)   { if (reg[RCND] & FCND(i)) { reg[RPC] += POFF9(i); } }
static inline void jsr(uint16_t i)  { reg[R7] = reg[RPC]; reg[RPC] = (FL(i)) ? reg[RPC] + POFF11(i) : reg[BR(i)]; }
static inline void jmp(uint16_t i)  { reg[RPC] = reg[BR(i)]; }
static inline void ld(uint16_t i)   { reg[DR(i)] = mr(reg[RPC] + POFF9(i)); uf(DR(i)); }
static inline void ldr(uint16_t i)  { reg[DR(i)] = mr(reg[SR1(i)] + POFF(i)); uf(DR(i)); }
static inline void lea(uint16_t i)  { reg[DR(i)] =reg[RPC] + POFF9(i); uf(DR(i)); }
static inline void st(uint16_t i)   { mw(reg[RPC] + POFF9(i), reg[DR(i)]); }
static inline void sti(uint16_t i)  { mw(mr(reg[RPC] + POFF9(i)), reg[DR(i)]); }
static inline void str(uint16_t i)  { mw(reg[SR1(i)] + POFF(i), reg[DR(i)]); }
static inline void rti(uint16_t i)  {} // unused
static inline void res(uint16_t i)  {} // unused
static inline void tgetc()        { reg[R0] = getchar(); }
static inline void tout()         { fprintf(stdout, "%c", (char)reg[R0]); }
static inline void tputs() {
  uint16_t *p = mem + reg[R0];
  while(*p) {
    fprintf(stdout, "%c", (char) *p);
    p++;
  }
}
static inline void tin()      { reg[R0] = getchar(); fprintf(stdout, "%c", reg[R0]); }
static inline void tputsp()   { /* Not Implemented */ }
static inline void tinu16()   { fscanf(stdin, "%hu", &reg[R0]); }
static inline void toutu16()  { fprintf(stdout, "%hu\n", reg[R0]); }

trp_ex_f trp_ex[10] = {tgetc, tout, tputs, tin, tputsp, thalt, tinu16, toutu16, tyld, tbrk};
static inline void trap(uint16_t i) { trp_ex[TRP(i) - trp_offset](); }
op_ex_f op_ex[NOPS] = {/*0*/ br, add, ld, st, jsr, and, ldr, str, rti, not, ldi, sti, jmp, res, lea, trap};

/**
  * Load an image file into memory.
  * @param fname the name of the file to load
  * @param offsets the offsets into memory to load the file
  * @param size the size of the file to load
*/
void ld_img(char *fname, uint16_t *offsets, uint16_t size) {
    FILE *in = fopen(fname, "rb");
    if (NULL == in) {
        fprintf(stderr, "Cannot open file %s.\n", fname);
        exit(1);
    }

    for (uint16_t s = 0; s < size; s += PAGE_SIZE) {
        uint16_t *p = mem + offsets[s / PAGE_SIZE];
        uint16_t writeSize = (size - s) > PAGE_SIZE ? PAGE_SIZE : (size - s);
        fread(p, sizeof(uint16_t), (writeSize), in);
    }
    
    fclose(in);
}

void run(char *code, char *heap) {
  while (running) {
    uint16_t i = mr(reg[RPC]++);
    op_ex[OPC(i)](i);
  }
}

// YOUR CODE STARTS HERE

void initOS() {
    // Initialize OS bookkeeping fields
    mem[0] = 0xFFFF;  // Set Cur_Proc_ID to no process running
    mem[1] = 0;       // Set Proc_Count to 0
    mem[2] = 0;       // Set OS_STATUS to not full
    
    // Initialize free page bitmap
    mem[3] = 0x1FFF;  // Mark pages 3-15 as free
    mem[4] = 0xFFFF;  // Mark pages 16-31 as free
}

uint16_t allocMem(uint16_t ptbr, uint16_t vpn, uint16_t read, uint16_t write) {
    // Find first free page frame
    for (int pfn = 3; pfn < 32; pfn++) {
        uint16_t bitmap_idx = pfn / 16;
        uint16_t bit_pos = 15 - (pfn % 16);
        
        if (mem[3 + bitmap_idx] & (1 << bit_pos)) {
            // Mark page as used in bitmap
            mem[3 + bitmap_idx] &= ~(1 << bit_pos);
            
            // Set up page table entry
            mem[ptbr + vpn] = (pfn << 11) |      // PFN in bits 15-11
                             ((write != 0) << 2) | // Write permission in bit 2
                             ((read != 0) << 1) |  // Read permission in bit 1
                             1;                    // Valid bit in bit 0
            
            return pfn;
        }
    }
    return 0;
}

int freeMem(uint16_t vpn, uint16_t ptbr) {
    uint16_t pte = mem[ptbr + vpn];
    if (!(pte & 0x1)) {  // Check if page is valid
        return 0;
    }

    uint16_t pfn = pte >> 11;
    uint16_t bitmap_word = pfn / 16;
    uint16_t bit_pos = 15 - (pfn % 16);
    
    // Mark page as free in bitmap
    mem[3 + bitmap_word] |= (1 << bit_pos);
    
    // Clear valid bit but maintain other bits
    mem[ptbr + vpn] &= ~0x1;
    
    return 1;
}

int createProc(char *fname, char *hname) {
    // Check if OS region is full
    if (mem[OS_STATUS] & 0x1) {
        printf("The OS memory region is full. Cannot create a new PCB.\n");
        return 0;
    }

    // Keep mem[0] as 0xFFFF
    mem[0] = 0xFFFF;

    // Get new PID and increment process count
    uint16_t pid = mem[Proc_Count];
    mem[Proc_Count]++;

    // Calculate PCB and page table locations
    uint16_t pcb_addr = 12 + (pid * PCB_SIZE);
    uint16_t ptbr = 0x1000 + (pid * 32);  // Page tables start at 0x1000

    // Initialize PCB - This is the key part we need to fix
    mem[pcb_addr + PID_PCB] = pid;
    mem[pcb_addr + PC_PCB] = 0x3000;    // Should be exactly 0x3000
    mem[pcb_addr + PTBR_PCB] = ptbr;    // Page table base register

    // Allocate and map code segment (2 pages)
    uint16_t code_offsets[CODE_SIZE];
    for (int i = 0; i < CODE_SIZE; i++) {
        uint16_t vpn = 6 + i;  // Code pages start at VPN 6
        uint16_t pfn = allocMem(ptbr, vpn, 0xFFFF, 0);
        if (pfn == 0) {
            printf("Cannot create code segment.\n");
            // Cleanup already allocated pages
            for (int j = 0; j < i; j++) {
                freeMem(6 + j, ptbr);
            }
            return 0;
        }
        code_offsets[i] = pfn << 11;
    }

    // Load code into allocated pages
    ld_img(fname, code_offsets, CODE_SIZE * PAGE_SIZE);

    // Allocate and map heap segment (2 pages)
    uint16_t heap_offsets[HEAP_INIT_SIZE];
    for (int i = 0; i < HEAP_INIT_SIZE; i++) {
        uint16_t vpn = 8 + i;  // Heap pages start at VPN 8
        uint16_t pfn = allocMem(ptbr, vpn, 0xFFFF, 0xFFFF);
        if (pfn == 0) {
            printf("Cannot create heap segment.\n");
            // Cleanup code pages and already allocated heap pages
            for (int j = 0; j < CODE_SIZE; j++) {
                freeMem(6 + j, ptbr);
            }
            for (int j = 0; j < i; j++) {
                freeMem(8 + j, ptbr);
            }
            return 0;
        }
        heap_offsets[i] = pfn << 11;
    }

    // Load heap into allocated pages
    ld_img(hname, heap_offsets, HEAP_INIT_SIZE * PAGE_SIZE);

    // Keep mem[0] as 0xFFFF after loading everything
    mem[0] = 0xFFFF;
    
    return 1;
}

void loadProc(uint16_t pid) {
    uint16_t pcb_addr = 12 + (pid * PCB_SIZE);
    
    // Update current process ID
    mem[Cur_Proc_ID] = pid;
    
    // Load process state into registers
    reg[RPC] = mem[pcb_addr + PC_PCB];
    reg[PTBR] = mem[pcb_addr + PTBR_PCB];
}

static inline void tbrk() {
    uint16_t vpn = reg[R0] >> 11;
    uint16_t read = (reg[R0] >> 1) & 1;
    uint16_t write = (reg[R0] >> 2) & 1;
    uint16_t allocate = reg[R0] & 1;
    uint16_t curProcID = mem[Cur_Proc_ID];
    
    if (allocate) {
        printf("Heap increase requested by process %d.\n", curProcID);

        uint16_t ptbr = reg[PTBR];
        uint16_t pte = mem[ptbr + vpn];
        
        if (pte & 0x1) {
            printf("Cannot allocate memory for page %d of pid %d since it is already allocated.\n", vpn, curProcID);
            return;
        }
        
        if (!allocMem(ptbr, vpn, read ? 0xFFFF : 0, write ? 0xFFFF : 0)) {
            printf("Cannot allocate more space for pid %d since there is no free page frames.\n", curProcID);
            return;
        }
    } else {
        printf("Heap decrease requested by process %d.\n", curProcID);
        if (!freeMem(vpn, reg[PTBR])) {
            printf("Cannot free memory of page %d of pid %d since it is not allocated.\n", vpn, curProcID);
            return;
        }
    }
}

static inline void thalt() {
    uint16_t pid = mem[Cur_Proc_ID];
    uint16_t pcb_addr = 12 + (pid * PCB_SIZE);
    
    // In PCB, restore PC to initial program counter value
    mem[pcb_addr + PC_PCB] = 0x3000;  // Always save as initial PC
    mem[pcb_addr + PTBR_PCB] = reg[PTBR];
    mem[pcb_addr + PID_PCB] = 0xFFFF;  // Mark as terminated
    
    // Free allocated pages
    uint16_t ptbr = reg[PTBR];
    for (int vpn = 6; vpn < 32; vpn++) {
        uint16_t pte = mem[ptbr + vpn];
        if (pte & 0x1) {  // If page is valid
            freeMem(vpn, ptbr);
        }
    }

    // Look for next runnable process
    for (int i = 0; i < mem[Proc_Count]; i++) {
        uint16_t next_pid = (pid + 1 + i) % mem[Proc_Count];
        uint16_t next_pcb = 12 + (next_pid * PCB_SIZE);
        if (mem[next_pcb + PID_PCB] != 0xFFFF) {
            loadProc(next_pid);
            return;
        }
    }

    running = false;
}

static inline void tyld() {
    uint16_t old_pid = mem[Cur_Proc_ID];
    uint16_t pcb_addr = 12 + (old_pid * PCB_SIZE);
    
    // Save current process state
    mem[pcb_addr + PC_PCB] = reg[RPC];
    mem[pcb_addr + PTBR_PCB] = reg[PTBR];
    
    // Find next runnable process
    uint16_t proc_count = mem[Proc_Count];
    uint16_t next_pid = old_pid;
    
    do {
        next_pid = (next_pid + 1) % proc_count;
        uint16_t next_pcb = 12 + (next_pid * PCB_SIZE);
        
        if (mem[next_pcb + PID_PCB] != 0xFFFF) {
            if (old_pid != next_pid){
                printf("We are switching from process %d to %d.\n", old_pid, next_pid);
                loadProc(next_pid);
                return;
            }
        }
    } while (next_pid != old_pid);
    
    // If we get here, continue with same process
    loadProc(old_pid);
}

static inline uint16_t mr(uint16_t address) {
    uint16_t vpn = address >> 11;
    uint16_t offset = address & 0x7FF;

    // Check for reserved region
    if (vpn < 3) {
        printf("Segmentation fault.\n");
        exit(1);
    }

    uint16_t pte = mem[reg[PTBR] + vpn];

    // Check valid bit (bit 0)
    if (!(pte & 0x1)) {
        printf("Segmentation fault inside free space.\n");
        exit(1);
    }

    // Check read permission (bit 1)
    if (!(pte & 0x2)) {
        exit(1); // Just exit without message for read permission violation
    }

    uint16_t pfn = (pte >> 11) & 0x1F;
    uint16_t physicalAddress = (pfn << 11) | offset;

    return mem[physicalAddress];
}

static inline void mw(uint16_t address, uint16_t val) {
    uint16_t vpn = address >> 11;
    uint16_t offset = address & 0x7FF;

    // Check for reserved region
    if (vpn < 3) {
        printf("Segmentation fault.\n");
        exit(1);
    }

    uint16_t pte = mem[reg[PTBR] + vpn];

    // Check valid bit (bit 0)
    if (!(pte & 0x1)) {
        printf("Segmentation fault inside free space.\n");
        exit(1);
    }

    // Check write permission (bit 2)
    if (!(pte & 0x4)) {
        printf("Cannot write to a read-only page.\n");
        exit(1);
    }

    uint16_t pfn = (pte >> 11) & 0x1F;
    uint16_t physicalAddress = (pfn << 11) | offset;

    mem[physicalAddress] = val;
}

// YOUR CODE ENDS HERE