/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MT6765_SSPM_OPP_H
#define _MT6765_SSPM_OPP_H

/*
 * SSPM's PVT table and log indexes allow sixteen rows per cluster.
 * Retain the OC bins, the first factory row, and the lowest idle row.
 * Negative entries denote the manually controlled OC voltages.
 */
static const signed char mt6765_l_factory_rows[NR_FREQ] = {
	-1, 0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
};

static const signed char mt6765_ll_factory_rows[NR_FREQ] = {
	-1, -1, -1, -1, -1, 0, 2, 4, 6, 7, 9, 10, 11, 12, 14, 15,
};

static inline int mt6765_sspm_oc_count(unsigned int id, unsigned int level)
{
	if (level != CPU_LEVEL_3)
		return 0;
	if (id == MT_CPU_DVFS_L)
		return MT6765_L_OC_OPP_COUNT;
	if (id == MT_CPU_DVFS_LL)
		return MT6765_LL_OC_OPP_COUNT;
	return 0;
}

static inline int mt6765_sspm_factory_row(unsigned int id, unsigned int level,
					unsigned int slot)
{
	if (!mt6765_sspm_oc_count(id, level))
		return slot;
	return id == MT_CPU_DVFS_L ? mt6765_l_factory_rows[slot] :
					mt6765_ll_factory_rows[slot];
}

#endif
