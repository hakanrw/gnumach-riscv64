/*
 * Copyright (c) 2023-2026 Free Software Foundation.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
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

#include <string.h>
#include <device/dtb.h>
#include <kern/debug.h>
#include <mach/vm_prot.h>
#include <riscv64/proc_reg.h>
#include <vm/pmap.h>
#include <vm/vm_page.h>

typedef void (*pmap_leaf_fn)(vm_offset_t va, pt_entry_t *pte,
                             void *arg);

static struct pmap kernel_pmap_store;
pmap_t kernel_pmap;

vm_offset_t kernel_virtual_start;
vm_offset_t kernel_virtual_end;
vm_offset_t kernel_phys_start;
vm_offset_t kernel_phys_end;

/* Largest usable RAM region reported by the device tree.  */
static phys_addr_t phys_mem_start;
static vm_size_t phys_mem_size;

extern const void __text_start;
extern const void _end;

static vm_offset_t heap_start;
static vm_offset_t heap_end;

static void
pmap_exclude_from_bootstrap_heap(phys_addr_t start, phys_addr_t end)
{
	phys_addr_t lower_end, upper_start;
	vm_size_t lower_size, upper_size;

	if (end <= heap_start || start >= heap_end)
		return;

	lower_end = trunc_page(start);
	upper_start = round_page(end);
	lower_size = lower_end > heap_start ? lower_end - heap_start : 0;
	upper_size = heap_end > upper_start ? heap_end - upper_start : 0;

	if (lower_size >= upper_size)
		heap_end = lower_end;
	else
		heap_start = upper_start;

	if (heap_start >= heap_end)
		panic("pmap: no physical memory available for bootstrap");
}

typedef enum {
	NO_CREATE,
	BOOT_ALLOC,
	PAGE_GRAB
} pmap_create_flag_t;

static void
pmap_create_table_and_link(pmap_create_flag_t create, pt_entry_t *entry)
{
	phys_addr_t pa;
	vm_page_t page;

	if (create == NO_CREATE)
		panic("pmap: pmap_create_table_and_link called with NO_CREATE");

	/* Create page table */
	if (create == PAGE_GRAB) {
		page = vm_page_grab(VM_PAGE_DIRECTMAP);
		if (page == VM_PAGE_NULL)
			panic("pmap: cannot allocate page table");
		pa = page->phys_addr;
	}
	else
		pa = vm_page_bootalloc(PAGE_SIZE);

	memset((void *) phystokv(pa), 0, PAGE_SIZE);

	/* Link the table into entry */
	*entry = pa_to_pte(pa) | RISCV_PTE_V;
}

/*
 *	Simple PTE walking routine below. Only works with
 *	VPN0-level 4KiB page mappings.
 *
 *	When create is BOOT_ALLOC/PAGE_GRAB, missing intermediate
 *	page tables are allocated as necessary to reach the VPN0 PTE.
 *
 *	When create is NO_CREATE, missing intermediate page tables
 *	are not allocated. Instead, visit is called with a NULL
 *	PTE pointer for each affected virtual page.
 *
 *	For both cases, the routine expects there to not be
 *	any leaf PTEs at VPN2/1 levels. If so, it will panic.
 *
 *	TODO: For megapage and gigapage mappings, the implementation
 *	must be changed to accommodate extended behaviour,
 *	and the new contract should be documented here.
 */
static void
pmap_walk_range(pmap_t pmap, vm_offset_t virt, vm_offset_t vend,
                pmap_create_flag_t create, pmap_leaf_fn visit, void *arg)
{
	unsigned int i, page_start, page_end;

	if ((virt & PAGE_MASK) || (vend & PAGE_MASK))
		panic("pmap: attempted unaligned walk");

	if (vend < virt)
		panic("pmap: invalid walk range");

	if (virt == vend)
		return;

	vend--; /* Implementation is inclusive. */

	/* Obtain VPN2:VPN1:VPN0 value from x:VPN2:VPN1:VPN0:page_offset */
	page_start = (virt >> RISCV_VPN0_SHIFT) & ((1 << 27) - 1);
	page_end = (vend >> RISCV_VPN0_SHIFT) & ((1 << 27) - 1);

	for (i = page_start; i <= page_end; i++) {
		pt_entry_t *ppage = NULL;
		vm_offset_t va;

		/*
		 *	Walk the intermediate page tables. A missing
		 *	table will terminate the walk when create is NO_CREATE.
		 */
		do {
			pt_entry_t *tmp = &pmap->root_table[i >> 18];

			if (RISCV_PTE_IS_LEAF(*tmp))
				panic("pmap: leaf PTE reached at VPN2");

			/* L1 page table is missing */
			if (!(*tmp & RISCV_PTE_V)) {
				if (create == NO_CREATE)
					break;

				/* Create L1 page table and link */
				pmap_create_table_and_link(create, tmp);
			}

			tmp = (pt_entry_t *) phystokv(pte_to_pa(*tmp));
			tmp = &tmp[(i >> RISCV_VPN_BITS) & RISCV_VPN_MASK];

			if (RISCV_PTE_IS_LEAF(*tmp))
				panic("pmap: leaf PTE reached at VPN1");

			/* L0 page table is missing */
			if (!(*tmp & RISCV_PTE_V)) {
				if (create == NO_CREATE)
					break;

				/* Create L0 page table and link */
				pmap_create_table_and_link(create, tmp);
			}

			tmp = (pt_entry_t *) phystokv(pte_to_pa(*tmp));
			ppage = &tmp[i & RISCV_VPN_MASK];
		} while (FALSE);

		va = virt + ((vm_offset_t)(i - page_start) << PAGE_SHIFT);
		visit(va, ppage, arg);
	}
}

static void
pmap_get_leaf_walk(vm_offset_t va, pt_entry_t *pte, void *rarg)
{
	pt_entry_t **arg = (pt_entry_t **)rarg;
	*arg = pte;
}

/*
 *	Return the VPN0-level PTE slot for a virtual address.
 *	Only supports 4KiB page mappings.
 *
 *	When create is BOOT_ALLOC/PAGE_GRAB, missing intermediate
 *	page tables are allocated as necessary to reach the VPN0 PTE.
 *
 *	When create is NO_CREATE, missing intermediate page tables
 *	are not allocated. NULL is returned if the VPN0 PTE
 *	cannot be reached.
 *
 *	TODO: A leaf PTE encountered at VPN2 or VPN1 causes a panic.
 *	Supporting megapage or gigapage mappings requires an
 *	extended implementation, see the comment on function
 *	pmap_walk_range.
 */
static pt_entry_t *
pmap_get_leaf(pmap_t pmap, vm_offset_t va, pmap_create_flag_t create)
{
	pt_entry_t *entry = NULL;

	pmap_walk_range(pmap, va, va + PAGE_SIZE,
			create, pmap_get_leaf_walk, &entry);

	return entry;
}

vm_offset_t
pmap_grab_page(void)
{
	vm_offset_t page;

	if (heap_end - heap_start < PAGE_SIZE)
		panic("pmap: not enough memory to initialize Mach");

	page = heap_start;
	heap_start += PAGE_SIZE;
	return page;
}

void
pmap_discover_physical_memory(struct dtb_node *node)
{
	struct dtb_prop prop;
	dtb_t dtb;
	phys_addr_t start;
	phys_addr_t kernel_start, kernel_end;
	phys_addr_t dtb_start, dtb_end;
	vm_size_t size, dtb_size;
	vm_size_t off = 0;

	prop = dtb_node_find_prop(node, "reg");
	assert(!DTB_IS_SENTINEL(prop));

	/*
	 *	TODO: We currently only consider a single largest
	 *	region of memory.  It appears to be a limitation
	 *	of the vm_page module, it can only handle a single
	 *	region at the given "seg_index", of which there are
	 *	only 4?
	 */
	while (off < prop.length) {
		start = dtb_prop_read_cells(&prop, node->address_cells, &off);
		size = dtb_prop_read_cells(&prop, node->size_cells, &off);
		if (size > phys_mem_size) {
			phys_mem_start = start;
			phys_mem_size = size;
		}
	}

	assert(phys_mem_size != 0);
	/* TODO: is VM_PAGE_SEG_DMA appropriate here? */
	vm_page_load(VM_PAGE_SEG_DMA, phys_mem_start,
	             phys_mem_start + phys_mem_size);

	kernel_start = (phys_addr_t) &__text_start;
	kernel_end = (phys_addr_t) &_end;
	dtb_get_location(&dtb, &dtb_size);
	dtb_start = (phys_addr_t) dtb;
	dtb_end = dtb_start + dtb_size;

	heap_start = round_page(phys_mem_start);
	heap_end = trunc_page(phys_mem_start + phys_mem_size);
	pmap_exclude_from_bootstrap_heap(kernel_start, kernel_end);
	pmap_exclude_from_bootstrap_heap(dtb_start, dtb_end);
}

void
pmap_bootstrap(void)
{
	pt_entry_t *root, *l1_kernel;
	vm_offset_t phys_mem_end, direct_map_start, va;
	phys_addr_t pa;
	unsigned int i, num_kernel_pages, num_giga_pages;

	kernel_pmap = &kernel_pmap_store;

	/*
	 * Paging is still disabled, so PC-relative symbol references resolve
	 * to the kernel's physical load addresses, not its linked VMAs.
	 */
	kernel_phys_start = (vm_offset_t) &__text_start;
	kernel_phys_end = (vm_offset_t) &_end;
	if (trunc_l1(kernel_phys_start) != kernel_phys_start)
		panic("pmap: kernel image is not superpage aligned");

	/* Cover the kernel image with a whole number of superpages.  */
	num_kernel_pages = (unsigned int)
		((kernel_phys_end - kernel_phys_start + RISCV_L1_SPAN - 1)
		 >> RISCV_VPN1_SHIFT);

	/*
	 *	Allocate the Sv39 root table and the kernel L1 table from
	 *	the bootstrap heap.  These are physical addresses; paging
	 *	is still disabled.  TODO: once the higher-half trampoline
	 *	lands, consumers must reach them through phystokv().
	 */
	root = (pt_entry_t *) pmap_grab_page();
	memset(root, 0, PAGE_SIZE);
	l1_kernel = (pt_entry_t *) pmap_grab_page();
	memset(l1_kernel, 0, PAGE_SIZE);

	/*
	 *	Map the kernel image at KERNEL_MAP_BASE with 2MiB
	 *	superpages: image offset O (physical
	 *	kernel_phys_start + O) maps to virtual
	 *	KERNEL_MAP_BASE + O.
	 */
	for (i = 0; i < num_kernel_pages; i++) {
		va = KERNEL_MAP_BASE + (vm_offset_t) i * RISCV_L1_SPAN;
		pa = (phys_addr_t) (kernel_phys_start
				    + (vm_offset_t) i * RISCV_L1_SPAN);
		l1_kernel[lin2vpn1(va)] = pa_to_pte(pa) | RISCV_PTE_LEAF_RWX;
	}
	root[lin2vpn2(KERNEL_MAP_BASE)] =
		pa_to_pte((phys_addr_t) l1_kernel) | RISCV_PTE_V;

	/*
	 *	Direct-map physical RAM at DIRECT_MAP_VA_BASE so that
	 *	phystokv()/kvtophys() hold: phystokv(pa) = pa +
	 *	DIRECT_MAP_VA_BASE.  Use 1GiB gigapages (one root entry
	 *	per gigabyte, e.g. root[258], root[259], ...).  The
	 *	physical range ends at phys_mem_start + phys_mem_size,
	 *	not at the bootstrap heap boundary.
	 */
	phys_mem_end = phys_mem_start + phys_mem_size;
	direct_map_start = trunc_l2(phys_mem_start);
	num_giga_pages = (unsigned int)
		((phys_mem_end - direct_map_start + RISCV_L2_SPAN - 1)
		 >> RISCV_VPN2_SHIFT);
	for (i = 0; i < num_giga_pages; i++) {
		pa = (phys_addr_t) (direct_map_start
				    + (vm_offset_t) i * RISCV_L2_SPAN);
		va = DIRECT_MAP_VA_BASE + (vm_offset_t) pa;
		root[lin2vpn2(va)] = pa_to_pte(pa) | RISCV_PTE_LEAF_RW;
	}

	/*
	 *	Temporary identity maps for the pre-paging window: the
	 *	running text, bootstrap stack, DTB and early console still
	 *	use physical addresses right after satp is enabled.  The
	 *	kernel image is covered by its containing 1GiB region.
	 */
	root[lin2vpn2(kernel_phys_start)] =
		pa_to_pte((phys_addr_t) trunc_l2(kernel_phys_start))
		| RISCV_PTE_LEAF_RWX;

	/* Activate Sv39.  */
	satp_write(satp_sv39((phys_addr_t) root));
	sfence_vma();

	kernel_pmap = &kernel_pmap_store;
	kernel_pmap->root_table = (pt_entry_t *) phystokv(root);

	/*
	 *	The kernel map starts right after the virtual range
	 *	covered by the kernel image mapping.
	 */
	kernel_virtual_start = KERNEL_MAP_BASE
			       + (vm_offset_t) num_kernel_pages * RISCV_L1_SPAN;
	kernel_virtual_end = VM_MAX_KERNEL_ADDRESS;

	/*
	 *	WARNING: from this point onwards, do not call the
	 *	pmap_grab_page function anymore. The responsibility
	 *	of managing the physical memory has been handed over
	 *	to the VM subsystem.
	 */
	vm_page_load_heap(VM_PAGE_SEG_DMA, heap_start, heap_end);
}

void
pmap_bootstrap_high(void)
{
	/*
	 *	We are in higher half memory now. Update stale physical
	 *	addresses. Then, remove the identity mapping of the
	 *	kernel.
	 */
	kernel_pmap = &kernel_pmap_store;
	kernel_pmap->root_table[lin2vpn2(kernel_phys_start)] = 0;
	sfence_vma();
}

void
pmap_virtual_space(vm_offset_t *start, vm_offset_t *end)
{
	*start = kernel_virtual_start;
	*end = kernel_virtual_end;
}

void
pmap_init(void)
{
	/*
	 *	TODO: What should we put here?
	 */
}

pmap_t
pmap_create(vm_size_t size)
{
	(void) size;
	panic("riscv64: pmap_create not implemented");
}

void
pmap_destroy(pmap_t pmap)
{
	(void) pmap;
	panic("riscv64: pmap_destroy not implemented");
}

void
pmap_reference(pmap_t pmap)
{
	if (pmap != PMAP_NULL)
		pmap->ref_count++;
}

void
pmap_enter(pmap_t pmap, vm_offset_t va, phys_addr_t pa,
           vm_prot_t prot, boolean_t wired)
{
	pt_entry_t *pte;
	pt_entry_t flags = RISCV_PTE_V | RISCV_PTE_A;

	if (pmap != kernel_pmap)
		panic("pmap_enter: user mappings not implemented");

	if ((va & PAGE_MASK) || (pa & PAGE_MASK))
		panic("pmap_enter: unaligned address");

	if (prot & VM_PROT_READ)
		flags |= RISCV_PTE_R;
	if (prot & VM_PROT_WRITE)
		flags |= RISCV_PTE_W | RISCV_PTE_D;
	if (prot & VM_PROT_EXECUTE)
		flags |= RISCV_PTE_X;

	if ((flags & RISCV_PTE_W) && !(flags & RISCV_PTE_R))
		panic("pmap_enter: invalid write-only mapping");

	if (!RISCV_PTE_IS_LEAF(flags))
		panic("pmap_enter: invalid permissions");

	pte = pmap_get_leaf(pmap, va,
			    vm_page_ready() ? PAGE_GRAB : BOOT_ALLOC);

	if (*pte & RISCV_PTE_V)
		panic("pmap_enter: replacement not implemented");

	*pte = pa_to_pte(pa) | flags;

	pmap->stats.resident_count++;
	if (wired)
		pmap->stats.wired_count++;

	/* Flush hardware VMA cache, as we just updated it. */
	sfence_vma();
}

void
pmap_remove(pmap_t pmap, vm_offset_t start, vm_offset_t end)
{
	(void) pmap;
	(void) start;
	(void) end;
	panic("riscv64: pmap_remove not implemented");
}

void
pmap_protect(pmap_t pmap, vm_offset_t start, vm_offset_t end,
	     vm_prot_t prot)
{
	(void) pmap;
	(void) start;
	(void) end;
	(void) prot;
	panic("riscv64: pmap_protect not implemented");
}

void
pmap_page_protect(phys_addr_t pa, vm_prot_t prot)
{
	(void) pa;
	(void) prot;
	panic("riscv64: pmap_page_protect not implemented");
}

void
pmap_change_wiring(pmap_t pmap, vm_offset_t va, boolean_t wired)
{
	(void) pmap;
	(void) va;
	(void) wired;
	panic("riscv64: pmap_change_wiring not implemented");
}

/*
 *	TODO: A leaf PTE encountered at VPN2 or VPN1 causes a panic.
 *	Supporting megapage or gigapage mappings requires an
 *	extended implementation, see the comment on function
 *	pmap_walk_range.
 */
phys_addr_t
pmap_extract(pmap_t pmap, vm_offset_t va)
{
	pt_entry_t *pte = pmap_get_leaf(pmap, trunc_page(va), NO_CREATE);

	if (pte == NULL || !(*pte & RISCV_PTE_V))
		return 0;

	return pte_to_pa(*pte) + (va & PAGE_MASK);
}

void
pmap_collect(pmap_t pmap)
{
	(void) pmap;
	panic("riscv64: pmap_collect not implemented");
}

int
pmap_whatis(pmap_t pmap, vm_offset_t va)
{
	(void) pmap;
	(void) va;
	panic("riscv64: pmap_whatis not implemented");
	return 0;
}

void
pmap_activate(pmap_t pmap, thread_t thread, int cpu)
{
	(void) pmap;
	(void) thread;
	(void) cpu;
	panic("riscv64: pmap_activate not implemented");
}

void
pmap_deactivate(pmap_t pmap, thread_t thread, int cpu)
{
	(void) pmap;
	(void) thread;
	(void) cpu;
	panic("riscv64: pmap_deactivate not implemented");
}

void
pmap_pageable(pmap_t pmap, vm_offset_t start, vm_offset_t end,
	      boolean_t pageable)
{
	(void) pmap;
	(void) start;
	(void) end;
	(void) pageable;
	panic("riscv64: pmap_pageable not implemented");
}

typedef struct
{
	vm_offset_t virt_start;
	phys_addr_t phys_start;
	pt_entry_t flags;
} pmap_map_bd_walk_t;

static void
pmap_map_bd_walk(vm_offset_t va, pt_entry_t *pte, void *rarg)
{
	pmap_map_bd_walk_t *arg = (pmap_map_bd_walk_t *) rarg;
	phys_addr_t pa = arg->phys_start
		+ (phys_addr_t)(va - arg->virt_start);

	if (*pte & RISCV_PTE_V)
		panic("pmap: leaf PTE is occupied");

	*pte = pa_to_pte(pa) | arg->flags;
}

vm_offset_t
pmap_map_bd(vm_offset_t virt, phys_addr_t start, phys_addr_t end,
	    vm_prot_t prot)
{
	pt_entry_t flags = RISCV_PTE_V | RISCV_PTE_A;
	pmap_map_bd_walk_t arg;

	if ((start & PAGE_MASK) || (end & PAGE_MASK))
		panic("pmap: unaligned physical range");

	if (end < start)
		panic("pmap: invalid physical range");

	if (end == start)
		return virt;

	if (prot & VM_PROT_READ)
		flags |= RISCV_PTE_R;
	if (prot & VM_PROT_WRITE)
		flags |= RISCV_PTE_W | RISCV_PTE_D;
	if (prot & VM_PROT_EXECUTE)
		flags |= RISCV_PTE_X;

	if ((flags & RISCV_PTE_W) && !(flags & RISCV_PTE_R))
		panic("pmap: invalid write-only mapping");

	if (!(flags & RISCV_PTE_X) && !(flags & RISCV_PTE_W)
	    && !(flags & RISCV_PTE_R))
		panic("pmap: invalid mapping");

	arg.virt_start = virt;
	arg.phys_start = start;
	arg.flags = flags;
	pmap_walk_range(kernel_pmap, virt, (end - start) + virt,
			vm_page_ready() ? PAGE_GRAB : BOOT_ALLOC,
			pmap_map_bd_walk, &arg);

	/* Flush hardware VMA cache, as we just updated it. */
	sfence_vma();
	return virt + (end - start);
}

pmap_mapwindow_t *
pmap_get_mapwindow(pt_entry_t entry)
{
	(void) entry;
	panic("riscv64: pmap_get_mapwindow not implemented");
}

void
pmap_put_mapwindow(pmap_mapwindow_t *map)
{
	(void) map;
	panic("riscv64: pmap_put_mapwindow not implemented");
}

void
pmap_clear_modify(phys_addr_t pa)
{
	(void) pa;
	panic("riscv64: pmap_clear_modify not implemented");
}

boolean_t
pmap_is_modified(phys_addr_t pa)
{
	(void) pa;
	panic("riscv64: pmap_is_modify not implemented");
	return FALSE;
}

void
pmap_clear_reference(phys_addr_t pa)
{
	(void) pa;
	panic("riscv64: pmap_clear_reference not implemented");
}

boolean_t
pmap_is_referenced(phys_addr_t pa)
{
	(void) pa;
	panic("riscv64: pmap_is_referenced not implemented");
	return FALSE;
}
