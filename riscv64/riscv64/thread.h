/* 
 * Mach Operating System
 * Copyright (c) 1991,1990,1989 Carnegie Mellon University
 * All Rights Reserved.
 * 
 * Permission to use, copy, modify and distribute this software and its
 * documentation is hereby granted, provided that both the copyright
 * notice and this permission notice appear in all copies of the
 * software, derivative works or modified versions, and any portions
 * thereof, and that both notices appear in supporting documentation.
 * 
 * CARNEGIE MELLON ALLOWS FREE USE OF THIS SOFTWARE IN ITS "AS IS"
 * CONDITION.  CARNEGIE MELLON DISCLAIMS ANY LIABILITY OF ANY KIND FOR
 * ANY DAMAGES WHATSOEVER RESULTING FROM THE USE OF THIS SOFTWARE.
 * 
 * Carnegie Mellon requests users of this software to return to
 * 
 *  Software Distribution Coordinator  or  Software.Distribution@CS.CMU.EDU
 *  School of Computer Science
 *  Carnegie Mellon University
 *  Pittsburgh PA 15213-3890
 * 
 * any improvements or extensions that they make and grant Carnegie Mellon
 * the rights to redistribute these changes.
 */
/*
 *	File:	machine/thread.h
 *
 *	This file contains the structure definitions for the thread
 *	state as applied to RISC-V processors.
 */

#ifndef	_RISCV64_THREAD_H_
#define _RISCV64_THREAD_H_

#include <mach/boolean.h>
#include <mach/machine/vm_types.h>
#include <mach/machine/fp_reg.h>
#include <mach/machine/thread_status.h>

#include <kern/lock.h>


/*
 *	riscv64_saved_state:
 *
 *	This structure corresponds to the state of user registers
 *	as saved upon kernel entry.  It lives in the pcb.
 *	It is also pushed onto the stack for exceptions in the kernel.
 */

struct riscv64_saved_state {
	unsigned long	t6;
	unsigned long	t5;
	unsigned long	t4;
	unsigned long	t3;
	unsigned long	s11;
	unsigned long	s10;
	unsigned long	s9;
	unsigned long	s8;
	unsigned long	s7;
	unsigned long	s6;
	unsigned long	s5;
	unsigned long	s4;
	unsigned long	s3;
	unsigned long	s2;
	unsigned long	a7;
	unsigned long	a6;
	unsigned long	a5;
	unsigned long	a4;
	unsigned long	a3;
	unsigned long	a2;
	unsigned long	a1;
	unsigned long	a0;
	unsigned long	s1;
	unsigned long	fp;
	unsigned long	t2;
	unsigned long	t1;
	unsigned long	t0;
	unsigned long	tp;
	unsigned long	gp;
	unsigned long	sp;
	unsigned long	ra;

	unsigned long	scause;
	unsigned long	stval;
	unsigned long	sepc;
	unsigned long	sstatus;
};

/*
 *	riscv64_exception_link:
 *
 *	This structure lives at the high end of the kernel stack.
 *	It points to the current thread`s user registers.
 */
struct riscv64_exception_link {
	struct riscv64_saved_state *saved_state;
};

/*
 *	riscv64_kernel_state:
 *
 *	This structure corresponds to the state of kernel registers
 *	as saved in a context-switch.  It lives at the base of the stack.
 */

struct riscv64_kernel_state {
	unsigned long	s11;
	unsigned long	s10;
	unsigned long	s9;
	unsigned long	s8;
	unsigned long	s7;
	unsigned long	s6;
	unsigned long	s5;
	unsigned long	s4;
	unsigned long	s3;
	unsigned long	s2;
	unsigned long	s1;
	unsigned long	fp;
	unsigned long	sp;
	unsigned long	ra;
};

/*
 *	Save area for user floating-point state.
 *	Allocated only when necessary.
 */

struct riscv64_fpsave_state {
	boolean_t		fp_valid;

	struct {
		struct riscv64_fp_save	fp_save_state;
		struct riscv64_fp_regs	fp_regs;
	};
};

/*
 *	riscv64_machine_state:
 *
 *	This structure corresponds to special machine state.
 *	It lives in the pcb.  It is not saved by default.
 */

struct riscv64_machine_state {
	struct riscv64_fpsave_state *ifps;
	struct riscv64_debug_state ids;
};

typedef struct pcb {
	struct riscv64_saved_state iss;

	struct riscv64_machine_state ims;
	decl_simple_lock_data(, lock)
#ifdef LINUX_DEV
	void *data;
#endif /* LINUX_DEV */
} *pcb_t;

/*
 *	On the kernel stack is:
 *	stack:	...
 *		struct riscv64_exception_link
 *		struct riscv64_kernel_state
 *	stack+KERNEL_STACK_SIZE
 */

#define STACK_IKS(stack)	\
	((struct riscv64_kernel_state *)((stack) + KERNEL_STACK_SIZE) - 1)
#define STACK_IEL(stack)	\
	((struct riscv64_exception_link *)STACK_IKS(stack) - 1)

#define KERNEL_STACK_ALIGN 16

#define USER_STACK_ALIGN 16

#define USER_REGS(thread)	(&(thread)->pcb->iss)


#define syscall_emulation_sync(task)	/* do nothing */


/* #include_next "thread.h" */

#endif	/* _RISCV64_THREAD_H_ */
