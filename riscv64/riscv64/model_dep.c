/*
 * Mach Operating System
 * Copyright (c) 1991,1990,1989, 1988 Carnegie Mellon University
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
 *	File:	model_dep.c
 *	Author:	Avadis Tevanian, Jr., Michael Wayne Young
 *
 *	Copyright (C) 1986, Avadis Tevanian, Jr., Michael Wayne Young
 *
 */

#include <inttypes.h>
#include <string.h>

#include <device/cons.h>
#include <device/dtb.h>

#include <mach/vm_param.h>
#include <mach/vm_prot.h>
#include <mach/machine.h>
#include <mach/machine/multiboot.h>
#include <mach/boolean.h>

#include <kern/assert.h>
#include <kern/cpu_number.h>
#include <kern/debug.h>
#include <kern/mach_clock.h>
#include <kern/macros.h>
#include <kern/printf.h>
#include <kern/startup.h>
#include <kern/smp.h>
#include <sys/types.h>
#include <vm/vm_page.h>
#include <vm/pmap.h>

#include <riscv64/model_dep.h>
#include <riscv64/db_interface.h>

#if	ENABLE_IMMEDIATE_CONSOLE
#include "immc.h"
#endif	/* ENABLE_IMMEDIATE_CONSOLE */

struct multiboot_raw_info boot_info;

/* Command line supplied to kernel.  */
char *kernel_cmdline = "";
uint32_t timebase_frequency = 10000000;

extern char	version[];

#ifdef LINUX_DEV
extern void linux_init(void);
#endif

/*
 * Find devices.  The system is alive.
 */
void machine_init(void)
{
	cninit();
	printf("%s\n", version);
	/* TODO: implement */
}

/* Conserve power on processor CPU.  */
void machine_idle (int cpu)
{
	panic("TODO: not implemented");
}

void machine_relax (void)
{
	panic("TODO: not implemented");
}

/*
 * Halt a cpu.
 */
void halt_cpu(void)
{
	panic("TODO: not implemented");
}

/*
 * Halt the system or reboot.
 */
void halt_all_cpus(boolean_t reboot)
{
	panic("TODO: not implemented");
}

void db_halt_cpu(void)
{
	halt_all_cpus(0);
}

void db_reset_cpu(void)
{
	halt_all_cpus(1);
}

static void
early_dtb_walk_visit_node(dtb_node_t node)
{
	struct dtb_node child;
	struct dtb_prop prop;
	vm_size_t off = 0;

	if (!strcmp(node->name, "cpus")) {
		prop = dtb_node_find_prop(node, "timebase-frequency");
		if (!DTB_IS_SENTINEL(prop) && prop.length == 4)
			timebase_frequency = dtb_prop_read_cells(&prop, 1, &off);
	}

	dtb_for_each_child (*node, child) {
		early_dtb_walk_visit_node(&child);
	}
}

static void
early_dtb_walk(void)
{
	struct dtb_node node;
	struct dtb_prop prop;

	node = dtb_root_node();

	/*
	 *	Look at top-level nodes and their props.
	 */
	dtb_for_each_child (node, node) {
		if (!strcmp(node.name, "chosen") || !strncmp(node.name, "chosen@", 7)) {
			prop = dtb_node_find_prop(&node, "bootargs");
			if (!DTB_IS_SENTINEL(prop) && ((const char *) prop.data)[0])
				kernel_cmdline = (const char *) prop.data;
			continue;
		}
		dtb_for_each_prop(node, prop) {
			if (!strcmp(prop.name, "device_type")
			    && !strcmp(prop.data, "memory")) {
				pmap_discover_physical_memory(&node);
			}
		}
		early_dtb_walk_visit_node(&node);
	}
}

/*
 *	C boot entrypoint - called by _start in boothdr.S.
 *	Running in physical address space, without paging.
 */
unsigned long boot_hart_id;

void
c_boot_entry(unsigned long hart_id, dtb_t dtb)
{
	kern_return_t kr;

	boot_hart_id = hart_id;

	kr = dtb_load(dtb);
	assert(kr == KERN_SUCCESS);

	early_dtb_walk();
	pmap_bootstrap();

	kr = dtb_load((dtb_t) phystokv(dtb));
	assert(kr == KERN_SUCCESS);

	if (kernel_cmdline[0])
		kernel_cmdline = (char *)phystokv(kernel_cmdline);
}

#include <mach/vm_prot.h>
#include <vm/pmap.h>
#include <mach/time_value.h>

vm_offset_t
timemmap(dev_t dev, vm_offset_t off, vm_prot_t prot)
{
	extern time_value_t *mtime;

	if (prot & VM_PROT_WRITE) return (-1);
	panic("TODO: not implemented");
}

void
startrtclock(void)
{
	panic("TODO: not implemented");
}

void
inittodr(void)
{
	panic("TODO: not implemented");
}

void
resettodr(void)
{
	panic("TODO: not implemented");
}

boolean_t
init_alloc_aligned(vm_size_t size, vm_offset_t *addrp)
{
	panic("TODO: not implemented");
	return FALSE;
}

void
panic_on_asmstub(void)
{
	panic("Panicking on unimplemented assembly stub.");
}
