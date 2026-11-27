/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2020 MediaTek Inc.
 */

#ifndef __MTK_CPUFREQ_PLATFORM_H__
#define __MTK_CPUFREQ_PLATFORM_H__

#include "mtk_cpufreq_internal.h"

/*
 * Keep SSPM for the rest of the SoC, but use the vendor AP DVFS path
 * for the CPU PLLs. The MT6765 firmware can acknowledge an OC row
 * without programming its frequency.
 */
#ifndef CONFIG_MTK_TINYSYS_SSPM_SUPPORT
#define CPU_DVFS_NOT_READY	1
#endif

#define SINGLE_CLUSTER 1

#define DVFS_CLUSTER_REMAPPING	1
#define DVFS_CLUSTER_LL	1
#define DVFS_CLUSTER_L	0
#define DVFS_CLUSTER_B	2

/* buck ctrl configs */
#define NORMAL_DIFF_VRSAM_VPROC		10000
#define MAX_DIFF_VSRAM_VPROC		35000
#define MIN_VSRAM_VOLT			85000
#define MAX_VSRAM_VOLT			112000
#define MIN_VPROC_VOLT			60000
#define MAX_VPROC_VOLT			112000

/*
 * The C65 cluster OC entries sit ahead of their factory OPPs.
 * The boot/PPM policy is deliberately capped at the first factory OPP;
 * userspace must explicitly lift that cap before an OC frequency is usable.
 */
#define MT6765_L_OC_OPP_COUNT		1
#define MT6765_L_OC_FREQ		2600000
#define MT6765_L_OC_VOLT		MAX_VPROC_VOLT
#define MT6765_LL_OC_OPP_COUNT		5
#define MT6765_LL_OC_FREQ		2300000
#define MT6765_LL_OC_VOLT		MAX_VPROC_VOLT

#define PMIC_CMD_DELAY_TIME	5
#define MIN_PMIC_SETTLE_TIME	5

#define PLL_SETTLE_TIME		20
#define POS_SETTLE_TIME		1

#define DVFSP_DT_NODE		"mediatek,mt6765-dvfsp"

#define CSRAM_BASE		0x00110800
#define CSRAM_SIZE		0x1400		/* 5K bytes */

#define DVFS_LOG_NUM		150
#define ENTRY_EACH_LOG		5

#include "mtk_cpufreq_sspm_opp.h"
unsigned int mt6765_sspm_eem_opp(unsigned int id, unsigned int row, bool volt);
void mt6765_update_opp_limits(struct mt_cpu_dvfs *p);
void mt6765_refresh_opp_voltage(struct mt_cpu_dvfs *p, int slot);
#ifdef CONFIG_HYBRID_CPU_DVFS
void mt6765_sspm_get_oc_opp(unsigned int id, unsigned int level,
				unsigned int slot, unsigned int *row);
void mt6765_sspm_set_oc_voltage(struct mt_cpu_dvfs *p, int slot);
#endif

extern struct mt_cpu_dvfs cpu_dvfs[NR_MT_CPU_DVFS];
extern struct buck_ctrl_t buck_ctrl[NR_MT_BUCK];
extern struct pll_ctrl_t pll_ctrl[NR_MT_PLL];
extern struct hp_action_tbl cpu_dvfs_hp_action[];
extern unsigned int nr_hp_action;

extern void prepare_pll_addr(enum mt_cpu_dvfs_pll_id pll_id);
extern void prepare_pmic_config(struct mt_cpu_dvfs *p);
extern unsigned int _cpu_dds_calc(unsigned int khz);
extern unsigned int get_cur_phy_freq(struct pll_ctrl_t *pll_p);
extern unsigned char get_clkdiv(struct pll_ctrl_t *pll_p);
extern unsigned char get_posdiv(struct pll_ctrl_t *pll_p);

#ifdef ENABLE_TURBO_MODE_AP
extern void mt_cpufreq_turbo_action(unsigned long action,
	unsigned int *cpus, enum mt_cpu_dvfs_id cluster_id);
#endif
extern int mt_cpufreq_turbo_config(enum mt_cpu_dvfs_id id,
	unsigned int turbo_f, unsigned int turbo_v);


extern int mt_cpufreq_regulator_map(struct platform_device *pdev);
extern int mt_cpufreq_dts_map(void);
extern unsigned int _mt_cpufreq_get_cpu_level(void);

/* CPU mask related */
extern unsigned int cpufreq_get_nr_clusters(void);
extern void cpufreq_get_cluster_cpus(struct cpumask *cpu_mask,
	unsigned int cid);
extern unsigned int cpufreq_get_cluster_id(unsigned int cpu_id);

#endif	/* __MTK_CPUFREQ_PLATFORM_H__ */
