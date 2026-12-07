/* 
 * Copyright (c) 1994 The University of Utah and
 * the Computer Systems Laboratory at the University of Utah (CSL).
 * All rights reserved.
 *
 * Permission to use, copy, modify and distribute this software is hereby
 * granted provided that (1) source code retains these copyright, permission,
 * and disclaimer notices, and (2) redistributions including binaries
 * reproduce the notices in supporting documentation, and (3) all advertising
 * materials mentioning features or use of this software display the following
 * acknowledgement: ``This product includes software developed by the
 * Computer Systems Laboratory at the University of Utah.''
 *
 * THE UNIVERSITY OF UTAH AND CSL ALLOW FREE USE OF THIS SOFTWARE IN ITS "AS
 * IS" CONDITION.  THE UNIVERSITY OF UTAH AND CSL DISCLAIM ANY LIABILITY OF
 * ANY KIND FOR ANY DAMAGES WHATSOEVER RESULTING FROM THE USE OF THIS SOFTWARE.
 *
 * CSL requests users of this software to return to csl-dist@cs.utah.edu any
 * improvements that they make and grant CSL redistribution rights.
 *
 *      Author: Bryan Ford, University of Utah CSL
 */
#ifndef _RISCV64_KERNEL_RISCV64_VM_PARAM_
#define _RISCV64_KERNEL_RISCV64_VM_PARAM_

#include <kern/macros.h>

/* XXX use xu/vm_param.h */
#include <mach/vm_param.h>

/* To avoid ambiguity in kernel code, make the name explicit */
#define VM_MIN_USER_ADDRESS VM_MIN_ADDRESS
#define VM_MAX_USER_ADDRESS VM_MAX_ADDRESS

#define DIRECT_MAP_VA_BASE	(0xffffffc000000000UL)

/* The virtual address at which the kernel image is linked.  */
#define VM_MIN_KERNEL_ADDRESS	KERNEL_MAP_BASE

#define INIT_VM_MIN_KERNEL_ADDRESS	VM_MIN_KERNEL_ADDRESS

#define VM_MAX_KERNEL_ADDRESS	(LINEAR_MAX_KERNEL_ADDRESS - LINEAR_MIN_KERNEL_ADDRESS + VM_MIN_KERNEL_ADDRESS)

/*
 * Reserve mapping room for the kernel map, which includes
 * the device I/O map and the IPC map.
 */
/*
 * Vm structures are quite bigger on 64 bit.
 * This should be well enough for 8G of physical memory; on the other hand,
 * maybe not all of them need to be in directly-mapped memory, see the parts
 * allocated with pmap_steal_memory().
 */
#define VM_KERNEL_MAP_SIZE (512 * 1024 * 1024)

/* This is the kernel address range in linear addresses.  */
#define LINEAR_MIN_KERNEL_ADDRESS	VM_MIN_KERNEL_ADDRESS
#define LINEAR_MAX_KERNEL_ADDRESS	(0xffffffffffffffffUL)

#define KERNEL_STACK_SIZE	(1*RISCV64_PGBYTES)
#define INTSTACK_SIZE		(1*RISCV64_PGBYTES)
						/* interrupt stack size */

/*
 *	Physical memory is direct-mapped to virtual memory by preserving
 *	the physical address as an offset from DIRECT_MAP_VA_BASE.
 */
#define phystokv(a)	((vm_offset_t)(a) + DIRECT_MAP_VA_BASE)
/*
 * This can only be used with addresses in the physical direct map.
 */
#define _kvtophys(a)	((vm_offset_t)(a) - DIRECT_MAP_VA_BASE)

/* Kernel virtual and linear addresses currently coincide.  */
#define kvtolin(a)	((vm_offset_t)(a) - VM_MIN_KERNEL_ADDRESS + LINEAR_MIN_KERNEL_ADDRESS)
#define lintokv(a)	((vm_offset_t)(a) - LINEAR_MIN_KERNEL_ADDRESS + VM_MIN_KERNEL_ADDRESS)

/*
 * Physical memory properties.
 */
#define VM_PAGE_DMA_LIMIT       DECL_CONST(0x1000000, UL)

#define VM_PAGE_MAX_SEGS 4
#define VM_PAGE_DMA32_LIMIT     DECL_CONST(0x100000000, UL)
#define VM_PAGE_DIRECTMAP_LIMIT (VM_MAX_KERNEL_ADDRESS \
				 - VM_MIN_KERNEL_ADDRESS \
				 - VM_KERNEL_MAP_SIZE + 1)
#define VM_PAGE_HIGHMEM_LIMIT   DECL_CONST(0x10000000000000, UL)

/*
 * Physical segment indexes.
 */
#define VM_PAGE_SEG_DMA         0

#if defined(VM_PAGE_DMA32_LIMIT) && (VM_PAGE_DMA32_LIMIT != VM_PAGE_DIRECTMAP_LIMIT)

#if VM_PAGE_DMA32_LIMIT < VM_PAGE_DIRECTMAP_LIMIT
#define VM_PAGE_SEG_DMA32       (VM_PAGE_SEG_DMA+1)
#define VM_PAGE_SEG_DIRECTMAP   (VM_PAGE_SEG_DMA32+1)
#define VM_PAGE_SEG_HIGHMEM     (VM_PAGE_SEG_DIRECTMAP+1)
#else /* VM_PAGE_DMA32_LIMIT > VM_PAGE_DIRECTMAP_LIMIT */
#define VM_PAGE_SEG_DIRECTMAP   (VM_PAGE_SEG_DMA+1)
#define VM_PAGE_SEG_DMA32       (VM_PAGE_SEG_DIRECTMAP+1)
#define VM_PAGE_SEG_HIGHMEM     (VM_PAGE_SEG_DMA32+1)
#endif

#else

#define VM_PAGE_SEG_DIRECTMAP   (VM_PAGE_SEG_DMA+1)
#define VM_PAGE_SEG_DMA32       VM_PAGE_SEG_DIRECTMAP   /* Alias for the DIRECTMAP segment */
#define VM_PAGE_SEG_HIGHMEM     (VM_PAGE_SEG_DIRECTMAP+1)
#endif

#endif /* _RISCV64_KERNEL_RISCV64_VM_PARAM_ */
