/*
 * Copyright (C) 2015 Spreadtrum Communications Inc.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */
#ifdef CONFIG_X86
#include "sprd_pmic_wdt.h"
#else
#include <asm/system_misc.h>
#endif
#include <linux/bitops.h>
#include <linux/cpumask.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/mfd/sprd/pmic_glb_reg.h>
#include <linux/mfd/syscon/sprd-glb.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/of_irq.h>
#include <linux/platform_device.h>
#include <linux/reboot.h>
#include <linux/regmap.h>
#include <linux/soc/sprd/sprd_sysfrt.h>
#include <linux/spi/spi-sprd-adi.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include "../base/regmap/internal.h"

#define WDG_INT_EN_BIT			BIT(0)
#define WDG_CNT_EN_BIT			BIT(1)
#define WDG_NEW_VER_EN			BIT(2)
#define WDG_INT_CLEAR_BIT		BIT(0)
#define WDG_RST_CLEAR_BIT		BIT(3)
#define WDG_LD_BUSY_BIT			BIT(4)
#define WDG_RST_EN_BIT			BIT(3)

#define ANA_RST_STATUS			ANA_REG_GLB_POR_RST_MONITOR
#define ANA_AGEN				ANA_REG_GLB_ARM_MODULE_EN
#define ANA_RTC_CLK_EN			ANA_REG_GLB_RTC_CLK_EN
#define AGEN_WDG_EN				BIT_ANA_WDG_EN
#define AGEN_RTC_WDG_EN			BIT_RTC_WDG_EN

#define WDG_CLK						32768
#define WDG_UNLOCK_KEY				0xE551
#define ANA_WDG_LOAD_TIMEOUT_NUM	(10000)

/*
* Definition of ANA_RST_STATUS(ANA_REG_GLB_POR_RST_MONITOR) register
* bit[0..7]: Reboot mode
* bit[9]: SYSDUMP enable/disable flag
*/

#define HWRST_STATUS_RECOVERY		(0x0020)
#define HWRST_STATUS_NORMAL		(0x0040)
#define HWRST_STATUS_ALARM		(0x0050)
#define HWRST_STATUS_SLEEP		(0x0060)
#define HWRST_STATUS_FASTBOOT		(0x0030)
#define HWRST_STATUS_SPECIAL		(0x0070)
#define HWRST_STATUS_PANIC		(0x0080)
#define HWRST_STATUS_CFTREBOOT		(0x0090)
#define HWRST_STATUS_AUTODLOADER	(0x00a0)
#define HWRST_STATUS_IQMODE		(0x00b0)
#define HWRST_STATUS_SPRDISK		(0x00c0)
#define HWRST_STATUS_SYSDUMP		(0x200)

#define HWRST_STATUS_SECURITY		(0x0002)

static struct spi_device *reboot_device;
static unsigned long sprd_wdt_base;
unsigned int reboot_mode_flag;
spinlock_t reboot_flag_lock;
int sysdump_status; /* used by sysdump.c */

#define WDG_LOAD_LOW		(sprd_wdt_base + 0x00)
#define WDG_LOAD_HIGH		(sprd_wdt_base + 0x04)
#define WDG_CTRL			(sprd_wdt_base + 0x08)
#define WDG_INT_CLR			(sprd_wdt_base + 0x0c)
#define WDG_INT_RAW			(sprd_wdt_base + 0x10)
#define WDG_INT_MSK			(sprd_wdt_base + 0x14)
#define WDG_CNT_LOW			(sprd_wdt_base + 0x18)
#define WDG_CNT_HIGH		(sprd_wdt_base + 0x1c)
#define WDG_LOCK			(sprd_wdt_base + 0x20)
#define WDG_CNT_RD_LOW		(sprd_wdt_base + 0x24)
#define WDG_CNT_RD_HIGH		(sprd_wdt_base + 0x28)
#define WDG_IRQVALUE_LOW	(sprd_wdt_base + 0x2c)
#define WDG_IRQVALUE_HIGH	(sprd_wdt_base + 0x30)

#define INTC_IRQ_MASK_STS (0x0000)
#define INTC_IRQ_RAW_STS  (0x0004)
#define INTC_IRQ_ENABLE   (0x0008)
#define INTC_IRQ_DISABLE  (0x000c)

static struct regmap *pmu_apb_gpr;
static struct regmap *aon_apb_gpr;
static struct regmap *sp_ahb_gpr;
static struct regmap *sp_int0_gpr;
static struct regmap *sp_int1_gpr;

void set_sysdump_enable(int on);
#ifdef CONFIG_SPRD_DMC_DRV
extern void sprd_ddr_force_light_sleep(void);
#endif

static int dump_regs_init(void)
{
	pr_debug("%s entry\n", __func__);

	aon_apb_gpr = syscon_regmap_lookup_by_compatible("sprd,sys-aon-apb");
	if (IS_ERR(aon_apb_gpr)) {
		pr_err("init fail, aon_apb_gpr\n");
		return PTR_ERR(aon_apb_gpr);
	}

	pmu_apb_gpr = syscon_regmap_lookup_by_compatible("sprd,sys-pmu-apb");
	if (IS_ERR(pmu_apb_gpr)) {
		pr_err("init fail, pmu_apb_gpr\n");
		return PTR_ERR(pmu_apb_gpr);
	}

	sp_ahb_gpr = syscon_regmap_lookup_by_compatible("sprd,sys-sp-ahb");
	if (IS_ERR(sp_ahb_gpr)) {
		pr_err("init fail, sp_ahb_gpr\n");
		return PTR_ERR(sp_ahb_gpr);
	}

	sp_int0_gpr = syscon_regmap_lookup_by_compatible("sprd,sys-sp-int");
	if (IS_ERR(sp_int0_gpr)) {
		pr_err("init fail, sp_int0_gpr\n");
		return PTR_ERR(sp_int0_gpr);
	}

	sp_int1_gpr = syscon_regmap_lookup_by_compatible("sprd,sys-sp-intc1");
	if (IS_ERR(sp_int1_gpr)) {
		pr_err("init fail, sp_intc1_gpr\n");
		return PTR_ERR(sp_int1_gpr);
	}

	pr_debug("%s dump register init success!\n", __func__);

	return 0;
}

static void sprd_dump_regs(void)
{
	int ret = 0;
	unsigned int reg_val = 0;

	pr_emerg("*  dump check cm4 registers                      *\n");

	if (pmu_apb_gpr) {
		ret = regmap_read(pmu_apb_gpr, REG_PMU_APB_PWR_STATUS1_DBG, &reg_val);
		pr_emerg("PWR_STATUS1_DBG:0x%x\n", reg_val);
		ret = regmap_read(pmu_apb_gpr, REG_PMU_APB_SLEEP_STATUS, &reg_val);
		pr_emerg("SLEEP_STATUS:0x%x\n", reg_val);
	}

	if (sp_ahb_gpr) {
		ret = regmap_read(sp_ahb_gpr, REG_SP_AHB_CM4_EB, &reg_val);
		pr_emerg("REG_SP_AHB_CM4_EB:0x%x\n", reg_val);
		ret = regmap_read(sp_ahb_gpr, REG_SP_AHB_CM4_SOFT_RST, &reg_val);
		pr_emerg("REG_SP_AHB_CM4_SOFT_RST:0x%x\n", reg_val);
		ret = regmap_read(sp_ahb_gpr, REG_SP_AHB_SLP_CTL, &reg_val);
		pr_emerg("REG_SP_AHB_SLP_CTL:0x%x\n", reg_val);
		ret = regmap_read(sp_ahb_gpr, REG_SP_AHB_CM4_MAIN_STATOUT, &reg_val);
		pr_emerg("REG_SP_AHB_CM4_MAIN_STATOUT:0x%x\n", reg_val);
	}

	if (sp_int0_gpr) {
		ret = regmap_read(sp_int0_gpr, INTC_IRQ_MASK_STS, &reg_val);
		pr_emerg("INTC_IRQ_MASK_STS:0x%x\n", reg_val);
		ret = regmap_read(sp_int0_gpr, INTC_IRQ_RAW_STS, &reg_val);
		pr_emerg("INTC_IRQ_RAW_STS:0x%x\n", reg_val);
		ret = regmap_read(sp_int0_gpr, INTC_IRQ_ENABLE, &reg_val);
		pr_emerg("INTC_IRQ_ENABLE:0x%x\n", reg_val);
		ret = regmap_read(sp_int0_gpr, INTC_IRQ_DISABLE, &reg_val);
		pr_emerg("INTC_IRQ_DISABLE:0x%x\n", reg_val);
	}

	if (sp_int1_gpr) {
		ret = regmap_read(sp_int1_gpr, INTC_IRQ_MASK_STS, &reg_val);
		pr_emerg("INTC_IRQ_MASK_STS:0x%x\n", reg_val);
		ret = regmap_read(sp_int1_gpr, INTC_IRQ_RAW_STS, &reg_val);
		pr_emerg("INTC_IRQ_RAW_STS:0x%x\n", reg_val);
		ret = regmap_read(sp_int1_gpr, INTC_IRQ_ENABLE, &reg_val);
		pr_emerg("INTC_IRQ_ENABLE:0x%x\n", reg_val);
		ret = regmap_read(sp_int1_gpr, INTC_IRQ_DISABLE, &reg_val);
		pr_emerg("INTC_IRQ_DISABLE:0x%x\n", reg_val);
	}

	if (aon_apb_gpr) {
		ret = regmap_read(aon_apb_gpr, REG_AON_APB_CM4_CFG_BUS, &reg_val);
		pr_emerg("CM4_CFG_BUS:0x%x\n", reg_val);
	}
	pr_emerg("*****************************************************\n");
}

void sprd_set_reboot_mode(const char *cmd)
{
	pr_info("sprd_set_reboot_mode:cmd=%s\n", cmd);

	spin_lock(&reboot_flag_lock);
	if (cmd && !(strncmp(cmd, "recovery", 8)))
		reboot_mode_flag |= HWRST_STATUS_RECOVERY;
	else if (cmd && !strncmp(cmd, "alarm", 5))
		reboot_mode_flag |= HWRST_STATUS_ALARM;
	else if (cmd && !strncmp(cmd, "fastsleep", 9))
		reboot_mode_flag |= HWRST_STATUS_SLEEP;
	else if (cmd && !strncmp(cmd, "bootloader", 10))
		reboot_mode_flag |= HWRST_STATUS_FASTBOOT;
	else if (cmd && !strncmp(cmd, "panic", 5))
		reboot_mode_flag |= HWRST_STATUS_PANIC;
	else if (cmd && !strncmp(cmd, "special", 7))
		reboot_mode_flag |= HWRST_STATUS_SPECIAL;
	else if (cmd && !strncmp(cmd, "cftreboot", 9))
		reboot_mode_flag |= HWRST_STATUS_CFTREBOOT;
	else if (cmd && !strncmp(cmd, "autodloader", 11))
		reboot_mode_flag |= HWRST_STATUS_AUTODLOADER;
	else if (cmd && !strncmp(cmd, "iqmode", 6))
		reboot_mode_flag |= HWRST_STATUS_IQMODE;
	else if (cmd && !strncmp(cmd, "sprdisk", 7))
		reboot_mode_flag |= HWRST_STATUS_SPRDISK;
	else if (cmd && !strncmp(cmd, "dumpenable", 10)) {
		pr_emerg("sprd_set_reboot_mode: enable sysdump!\n");
		reboot_mode_flag |= HWRST_STATUS_SYSDUMP;
	} else if (cmd && !strncmp(cmd, "dumpdisable", 11)) {
		pr_emerg("sprd_set_reboot_mode: disable sysdump!\n");
		reboot_mode_flag &= ~(HWRST_STATUS_SYSDUMP);
	} else if (cmd && !strncmp(cmd, "tospanic", 8)) {
		reboot_mode_flag |= HWRST_STATUS_SECURITY;
	} else
		reboot_mode_flag = HWRST_STATUS_NORMAL;

	spin_unlock(&reboot_flag_lock);
}

void set_sysdump_enable(int on)
{
	unsigned int val = 0;

	val = sprd_adi_read(reboot_device, ANA_RST_STATUS);
	pr_emerg("set_sysdump_enable: get rst mode  value is = %x\n", val);

	if (on) {
		pr_emerg("sprd_set_reboot_mode: enable sysdump!\n");
		val |= HWRST_STATUS_SYSDUMP;
		sprd_adi_raw_write(reboot_device, ANA_RST_STATUS, val);
	} else {
		pr_emerg("sprd_set_reboot_mode: disable sysdump!\n");
		val &= ~(HWRST_STATUS_SYSDUMP);
		sprd_adi_raw_write(reboot_device, ANA_RST_STATUS, val);
	}
}

static inline void sprd_load_time_vale(unsigned int value)
{
	sprd_adi_raw_write(reboot_device, WDG_LOAD_HIGH,
			   (uint16_t) (((value) >> 16) & 0xffff));
	sprd_adi_raw_write(reboot_device, WDG_LOAD_LOW,
			   (uint16_t) ((value) & 0xffff));
}

static void sprd_turnon_watchdog(unsigned int ms)
{
	uint32_t cnt = (ms * 1000) / WDG_CLK;

	/*enable interface clk */
	sprd_adi_set(reboot_device, ANA_AGEN, AGEN_WDG_EN);

	/*enable work clk */
	sprd_adi_set(reboot_device, ANA_RTC_CLK_EN, AGEN_RTC_WDG_EN);
	sprd_adi_raw_write(reboot_device, WDG_LOCK, WDG_UNLOCK_KEY);
	sprd_adi_set(reboot_device, WDG_CTRL, WDG_NEW_VER_EN);
	sprd_load_time_vale(cnt);

	sprd_adi_set(reboot_device, WDG_CTRL,
		     (WDG_CNT_EN_BIT | WDG_RST_EN_BIT));
	sprd_adi_raw_write(reboot_device, WDG_LOCK,
			   (uint16_t) (~WDG_UNLOCK_KEY));
}

static void arch_reset(char mode, const char *cmd)
{
	sprd_adi_raw_write(reboot_device, ANA_RST_STATUS, reboot_mode_flag);
	if (mode == REBOOT_WDT)
		sprd_turnon_watchdog(400);
	else
		sprd_turnon_watchdog(50);
#ifdef CONFIG_SPRD_DMC_DRV
	sprd_ddr_force_light_sleep();
#endif
}

static void sprd_restart_handle(enum reboot_mode reboot_mode, const char *cmd)
{
	arch_reset(reboot_mode, cmd);

	mdelay(1000);

	pr_info("reboot failed!\n");

	while (1)
		;
}

static void sprd_restart_prepare(const char *cmd)
{
	sprd_set_reboot_mode(cmd);
}

static struct of_device_id sprd_reboot_of_match[] = {
	{.compatible = "sprd,sc2723t-wdt",},
	{.compatible = "sprd,sc2731-wdt",},
	{.compatible = "sprd,sc2721-wdt",},
	{.compatible = "sprd,sc2720-wdt",},
	{}
};

static irqreturn_t pmic_wdt_isr(int irq, void *dev_id)
{
	pr_err("%s occurred!!\n", __func__);

	pr_emerg("sprd_sysfrt_read 0x%llx\n", sprd_sysfrt_read());
	pr_emerg("*****************************************************\n");
	pr_emerg("*  dump pmic watchdog register                      *\n");
	pr_emerg("*****************************************************\n");
	pr_emerg("LOAD_L:0x%x\n", sprd_adi_read(reboot_device, WDG_LOAD_LOW));
	pr_emerg("LOAD_H:0x%x\n", sprd_adi_read(reboot_device, WDG_LOAD_HIGH));
	pr_emerg("CTRL: 0x%x\n", sprd_adi_read(reboot_device, WDG_CTRL));
	pr_emerg("INT_C:0x%x\n", sprd_adi_read(reboot_device, WDG_INT_CLR));
	pr_emerg("INT_R:0x%x\n", sprd_adi_read(reboot_device, WDG_INT_RAW));
	pr_emerg("INT_M:0x%x\n", sprd_adi_read(reboot_device, WDG_INT_MSK));
	pr_emerg("CNT_L:0x%x\n", sprd_adi_read(reboot_device, WDG_CNT_LOW));
	pr_emerg("CNT_H:0x%x\n", sprd_adi_read(reboot_device, WDG_CNT_HIGH));
	pr_emerg("LOCK :0x%x\n", sprd_adi_read(reboot_device, WDG_LOCK));
	pr_emerg("CNT_L:0x%x\n", sprd_adi_read(reboot_device, WDG_CNT_RD_LOW));
	pr_emerg("CNT_H:0x%x\n", sprd_adi_read(reboot_device, WDG_CNT_RD_HIGH));
	pr_emerg("I_L:0x%x\n", sprd_adi_read(reboot_device, WDG_IRQVALUE_LOW));
	pr_emerg("I_H:0x%x\n", sprd_adi_read(reboot_device, WDG_IRQVALUE_HIGH));
	pr_emerg("*****************************************************\n");

	sprd_dump_regs();
	pr_emerg("sprd_sysfrt_read 0x%llx\n", sprd_sysfrt_read());

	disable_irq(irq);
	panic("pmic_watchdog_timeout");

	return IRQ_HANDLED;
}

static int sprd_reboot_probe(struct platform_device *pdev)
{
	int ret = 0;
	u32 value = 0;
	struct device_node *node = pdev->dev.of_node;
	struct regmap *sprd_reboot;
	u32 irq;

	sprd_reboot = dev_get_regmap(pdev->dev.parent, NULL);
	if (!sprd_reboot) {
		dev_err(&pdev->dev, "sprd reboot probe failed!\n");
		return -EINVAL;
	}

	reboot_device = to_spi_device(sprd_reboot->dev);
	if (!reboot_device) {
		dev_err(&pdev->dev, "sprd reboot device probe failed!\n");
		return -EINVAL;
	}

	ret = of_property_read_u32(node, "reg", &value);
	if (ret) {
		dev_err(&pdev->dev, "sprd reboot probe failed!\n");
		return -EINVAL;
	}

	sprd_wdt_base = (unsigned long)value;

	ret = dump_regs_init();
	if (ret)
		dev_warn(&pdev->dev, "%s failed, ret=%d\n", __func__, ret);

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		dev_warn(&pdev->dev, "%s can't parse pmic_wdt_isr\n", __func__);
	else {
		ret = devm_request_threaded_irq(&pdev->dev, irq,
						NULL, pmic_wdt_isr,
						IRQF_NO_SUSPEND | IRQF_ONESHOT,
						"pmic_wdt", NULL);
		if (ret)
			dev_warn(&pdev->dev, "pmic_wdt_isr register failed\n");
        }

#ifdef CONFIG_X86
	x86_pm_restart_prepare = sprd_restart_prepare;
	x86_pm_restart = sprd_restart_handle;
#else
	arm_pm_restart_prepare = sprd_restart_prepare;
	arm_pm_restart = sprd_restart_handle;
#endif
	dev_info(&pdev->dev, "PMIC Watchdog probe OK!\n");
	spin_lock_init(&reboot_flag_lock);
	reboot_mode_flag = 0;

#if defined(CONFIG_SPRD_DEBUG) && defined(CONFIG_SPRD_SYSDUMP)
	pr_emerg("userdebug enable sysdump in default !!!\n");
	sprd_set_reboot_mode("dumpenable");
	set_sysdump_enable(1);
	sysdump_status = 1;
#endif
	return ret;
}

static struct platform_driver sprd_reboot_driver = {
	.probe = sprd_reboot_probe,
	.driver = {
		.name = "sprd-pmic-wdt",
		.of_match_table = sprd_reboot_of_match,
	},
};

static int __init sprd_reboot_init(void)
{
	return platform_driver_register(&sprd_reboot_driver);
}

device_initcall(sprd_reboot_init);
MODULE_DESCRIPTION("SPREADTRUM PMIC Watchdog Driver");
MODULE_LICENSE("GPL v2");
