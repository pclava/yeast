/*
 * Memory layout definitions
 *
 * - pclava 13 oct 2026
 */

#pragma once

/* === Virtual User Memory === */
#define UTEXT0          0x00400000
#define UDATA0          0x10010000
#define STACKTOP        0x80000000  // top of stack (not part of stack! 0x7fffffff is the last accessible byte)
#define STACK0          0x7ffffffc  // First word of stack
#define STACK_PG0       0x7ffff000  // First page of the stack
#define HEAP0           0x10080000
#define HEAPLIM         0x10400000  // Allow for 3.5 mb of heap, should be enough?

/* === Physical User Memory @ 0x00001000 === */
#define UMEM_START      0x00001000
#define UMEM_LIMIT      0x003fffff
#define UMEM_ALIASDIFF  0x8f000000
#define UMEM_ALIAS      0x8f001000  // Addresses in this space get translated by UMEM_ALIASDIFF:
#define UMEM_ALIASLIMIT 0x8f3fffff  // this allows the kernel to write to physical memory while bypassing the TLB

/* === Kernel Memory @ 0x90000000 === */
#define KTEXT0          0x80000000
#define KDATA0          0x90000000
#define EXC_VEC         KDATA0
#define TRAPFRAME       0x90000004
#define PAGETABLE0      0x91000000  // A process's page table starts at PAGETABLE0 + PID*PT_SIZE
#define KSTACK0         0x9ffffffc  // Each context has a 1 page stack at KSTACK0 - PG_SIZE*CONTEXT_ID
#define PT_SIZE         0x00200000  // Size of a single process's page table, in bytes

/* === MMIO @ 0xFFFF0000 === */
#define VGA_MEMORY      0xFFFF0000
#define KEY_REG         0xFFFFFA00  // Single byte: scancodes get sent here on key interrupt
#define DISPL_CTL       0xFFFFFA01  // Single byte: 1 for graphics mode, 0 for text mode (starts at 0)
#define DSK_SECT        0xFFFFFA04
#define DSK_ADDR        0xFFFFFA08
#define DSK_CTRL        0xFFFFFA0c
#define DSK_STAT        0xFFFFFA0d