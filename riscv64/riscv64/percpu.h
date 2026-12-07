/*
 * Copyright (c) 2023 Free Software Foundation, Inc.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef _PERCPU_H_
#define _PERCPU_H_

struct percpu;

#if NCPUS > 1

#define percpu_assign(stm, val)
/* TODO: implement */
#define percpu_get(typ, stm)
/* TODO: implement */
#define percpu_ptr(typ, stm)
/* TODO: implement */
#else

#define percpu_assign(stm, val)     \
MACRO_BEGIN                         \
        percpu_array[0].stm = val;  \
MACRO_END
#define percpu_get(typ, stm)        \
        (percpu_array[0].stm)
#define percpu_ptr(typ, stm)        \
        (&percpu_array[0].stm)

#endif

#include <kern/processor.h>
#include <mach/mach_types.h>

struct percpu {
    struct percpu	*self;
    int			cpu_id;
    struct processor	processor;
    thread_t		active_thread;
    vm_offset_t		active_stack;
};

extern struct percpu percpu_array[NCPUS];

void init_percpu(int cpu);

#endif /* _PERCPU_H_ */
