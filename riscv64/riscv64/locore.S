/*
 * Mach Operating System
 * Copyright (c) 1993,1992,1991,1990 Carnegie Mellon University
 * Copyright (c) 1991 IBM Corporation
 * All Rights Reserved.
 *
 * Permission to use, copy, modify and distribute this software and its
 * documentation is hereby granted, provided that both the copyright
 * notice and this permission notice appear in all copies of the
 * software, derivative works or modified versions, and any portions
 * thereof, and that both notices appear in supporting documentation,
 * and that the nema IBM not be used in advertising or publicity
 * pertaining to distribution of the software without specific, written
 * prior permission.
 *
 * CARNEGIE MELLON AND IBM ALLOW FREE USE OF THIS SOFTWARE IN ITS "AS IS"
 * CONDITION.  CARNEGIE MELLON AND IBM DISCLAIM ANY LIABILITY OF ANY KIND FOR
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

#include <mach/machine/asm.h>

/*
 * Allocate recovery and retry tables.
 */
/* TODO */
	/* RECOVER_TABLE_START */
	/* RETRY_TABLE_START */

/*
 * Timing routines.
 */
#if	STAT_TIME

#define	TIME_TRAP_UENTRY
#define	TIME_TRAP_SENTRY
#define	TIME_TRAP_UEXIT
#define	TIME_INT_ENTRY
#define	TIME_INT_EXIT

#else	/* microsecond timing */

/*
 * Switch to a new timer.
 */
ENTRY(timer_switch)
	call panic_on_asmstub

/*
 * Initialize the first timer for a CPU.
 */
ENTRY(start_timer)
	call panic_on_asmstub

#endif	/* accurate timing */

/**/

/*
 * Trap/interrupt entry points.
 */

/*
 *	Called as a function, makes the current thread
 *	return from the kernel as if from an exception.
 */

ENTRY(thread_exception_return)
	call panic_on_asmstub

ENTRY(thread_bootstrap_return)
	call panic_on_asmstub

/*
 *	Called as a function, makes the current thread
 *	return from the kernel as if from a syscall.
 *	Takes the syscall's return code as an argument.
 */

ENTRY(thread_syscall_return)
	call panic_on_asmstub

ENTRY(call_continuation)
	call panic_on_asmstub

ENTRY(all_intrs)
	call panic_on_asmstub

#if	MACH_KDB
ENTRY(kdb_kintr)
	call panic_on_asmstub
#endif	/* MACH_KDB */

#if	MACH_TTD
/*
 * Same code as that above for the keyboard entry into kdb.
 */
ENTRY(kttd_intr)
	call panic_on_asmstub
#endif	/* MACH_TTD */

ENTRY(syscall)
	call panic_on_asmstub
END(syscall)


/**/
/*
 * Utility routines.
 */

/*
 * Copy from user address space - generic version.
 * arg0:	user address
 * arg1:	kernel address
 * arg2:	byte count
 */
ENTRY(copyin)
	call panic_on_asmstub

/*
 * Copy from user address space - version for copying messages.
 * arg0:	user address
 * arg1:	kernel address
 * arg2:	byte count - must be a multiple of four
 * arg3:	kernel byte count
 */
ENTRY(copyinmsg)
	call panic_on_asmstub

/*
 * Copy to user address space - generic version.
 * arg0:	kernel address
 * arg1:	user address
 * arg2:	byte count
 */
ENTRY(copyout)
	call panic_on_asmstub

/*
 * Copy to user address space - version for copying messages.
 * arg0:	kernel address
 * arg1:	user address
 * arg2:	byte count - must be a multiple of four
 */
ENTRY(copyoutmsg)
	call panic_on_asmstub

/*
 * Done with recovery and retry tables.
 */
/* TODO */
	/* RECOVER_TABLE_END */
	/* RETRY_TABLE_END */
/*
 * cpu_shutdown()
 * Force reboot
 */
Entry(cpu_shutdown)
	call panic_on_asmstub
