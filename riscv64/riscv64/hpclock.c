/*
 * Copyright (c) 2026 Hakan Candar.
 * (This file is trivial anyway. I am not sure if copyright applies here)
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

#include <stdint.h>

#include <kern/debug.h>
#include <kern/mach_clock.h>

#include <riscv64/proc_reg.h>
#include <riscv64/model_dep.h>

uint32_t
hpclock_read_counter(void)
{
	return time_read();
}

uint32_t
hpclock_get_counter_period_nsec(void)
{
	return 1000000000U / timebase_frequency;
}
