/*
 * Copyright (c) 2024 Free Software Foundation.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#ifndef	_MACHINE_SPL_H_
#define	_MACHINE_SPL_H_

#include <riscv64/proc_reg.h>

/*
 *	This file defines the interrupt priority levels used by
 *	machine-dependent code.
 */

typedef int		spl_t;

#define SPL0		0
#define SPL7		7

/* Enable supervisor interrupts. */
static inline void spl0(void)
{
	asm volatile("": : :"memory");
	csr_set_most5(sstatus, SSTATUS_SIE);
}

/* Disable supervisor interrupts, returning previous SPL.  */
static inline spl_t spl7(void)
{
	unsigned long status = csr_clear_most5(sstatus, SSTATUS_SIE);
	asm volatile("": : :"memory");

	return (status & SSTATUS_SIE) ? SPL0 : SPL7;
}

static inline void splx(spl_t spl)
{
	if (spl == SPL0)
		spl0();
	else
		(void) spl7();
}

static inline void spl0_irq(void)
{
	__atomic_signal_fence(__ATOMIC_RELEASE);
}

static inline void spl7_irq(void)
{
	__atomic_signal_fence(__ATOMIC_ACQUIRE);
}

#define splhigh		spl7
#define splsoftclock	spl7
#define splnet		spl7
#define splhdw		spl7
#define splbio		spl7
#define spldcm		spl7
#define spltty		spl7
#define splimp		spl7
#define splvm		spl7
#define splclock	spl7
#define splsched	spl7

#define spl1		spl7
#define spl2		spl7
#define spl3		spl7
#define spl4		spl7
#define spl5		spl7
#define spl6		spl7

#define assert_splsched() assert(splsched() == SPL7)

extern int spl_init;

static inline void setsoftclock(void)
{
	__builtin_unreachable();
}

#endif	/* _MACHINE_SPL_H_ */
