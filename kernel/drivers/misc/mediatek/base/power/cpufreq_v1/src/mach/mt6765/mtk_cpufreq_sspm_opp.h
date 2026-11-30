/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MT6765_SSPM_OPP_H
#define _MT6765_SSPM_OPP_H

/*
 * C65 gets one opt-in OC slot per CPU cluster. Keep the factory ceiling
 * in slot 1 and keep factory slots 2 through 15 at their original indexes.
 * The factory slot 1 is the only row displaced. CCI and other bins are
 * unchanged.
 */
static inline unsigned int mt6765_c65_source_offset(unsigned int id,
						     unsigned int level)
{
	if (level != CPU_LEVEL_3)
		return 0;
	if (id == MT_CPU_DVFS_L)
		return MT6765_L_OC_OPP_COUNT;
	if (id == MT_CPU_DVFS_LL)
		return MT6765_LL_OC_OPP_COUNT;
	return 0;
}

static inline unsigned int mt6765_sspm_oc_count(unsigned int id,
						unsigned int level)
{
	return !!mt6765_c65_source_offset(id, level);
}

static inline int mt6765_sspm_factory_row(unsigned int id, unsigned int level,
					 unsigned int slot)
{
	if (mt6765_sspm_oc_count(id, level) && slot < 2)
		return (int)slot - 1;

	return slot;
}

static inline unsigned int mt6765_sspm_source_row(unsigned int id,
						  unsigned int level,
						  unsigned int slot)
{
	int factory = mt6765_sspm_factory_row(id, level, slot);

	if (factory < 0)
		return 0;

	return mt6765_c65_source_offset(id, level) + factory;
}

#endif
