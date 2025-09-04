/*
 * ILITEK Touch IC driver
 *
 * Copyright (C) 2011 ILI Technology Corporation.
 *
 * Author: Dicky Chiang <dicky_chiang@ilitek.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 */

#include "ilitek.h"

#define DTS_INT_GPIO	"touch,irq-gpio"
#define DTS_RESET_GPIO	"touch,reset-gpio"
#define DTS_OF_NAME	"tchip,ilitek"

void ilitek_plat_tp_reset(void)
{
	ipio_info("edge delay = %d\n", idexvv->rst_edge_delay);

	/* Need accurate power sequence, do not change it to msleep */
	gpio_direction_output(idexvv->tp_rst, 1);
	mdelay(1);
	gpio_set_value(idexvv->tp_rst, 0);
	mdelay(5);
	gpio_set_value(idexvv->tp_rst, 1);
	mdelay(idexvv->rst_edge_delay);
}

void ilitek_plat_input_register(void)
{
	ipio_info();

	idexvv->input = input_allocate_device();
	if (ERR_ALLOC_MEM(idexvv->input)) {
		ipio_err("Failed to allocate touch input device\n");
		input_free_device(idexvv->input);
		return;
	}

	idexvv->input->name = idexvv->hwif->name;
	idexvv->input->phys = idexvv->phys;
	idexvv->input->dev.parent = idexvv->dev;
	idexvv->input->id.bustype = idexvv->hwif->bus_type;
       ipio_info();
	/* set the supported event type for input device */
	set_bit(EV_ABS, idexvv->input->evbit);
	set_bit(EV_SYN, idexvv->input->evbit);
	set_bit(EV_KEY, idexvv->input->evbit);
	set_bit(BTN_TOUCH, idexvv->input->keybit);
	set_bit(BTN_TOOL_FINGER, idexvv->input->keybit);
	set_bit(INPUT_PROP_DIRECT, idexvv->input->propbit);

	input_set_abs_params(idexvv->input, ABS_MT_POSITION_X, TOUCH_SCREEN_X_MIN, idexvv->panel_wid - 1, 0, 0);
	input_set_abs_params(idexvv->input, ABS_MT_POSITION_Y, TOUCH_SCREEN_Y_MIN, idexvv->panel_hei - 1, 0, 0);
	input_set_abs_params(idexvv->input, ABS_MT_TOUCH_MAJOR, 0, 255, 0, 0);
	input_set_abs_params(idexvv->input, ABS_MT_WIDTH_MAJOR, 0, 255, 0, 0);

	if (MT_PRESSURE)
		input_set_abs_params(idexvv->input, ABS_MT_PRESSURE, 0, 255, 0, 0);

	if (MT_B_TYPE) {
#if KERNEL_VERSION(3, 7, 0) <= LINUX_VERSION_CODE
		input_mt_init_slots(idexvv->input, MAX_TOUCH_NUM, INPUT_MT_DIRECT);
#else
		input_mt_init_slots(idexvv->input, MAX_TOUCH_NUM);
#endif /* LINUX_VERSION_CODE */
	} else {
		input_set_abs_params(idexvv->input, ABS_MT_TRACKING_ID, 0, MAX_TOUCH_NUM, 0, 0);
	}

	/* Gesture keys register */
	input_set_capability(idexvv->input, EV_KEY, KEY_POWER);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_UP);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_DOWN);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_LEFT);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_RIGHT);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_O);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_E);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_M);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_W);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_S);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_V);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_Z);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_C);
	input_set_capability(idexvv->input, EV_KEY, KEY_GESTURE_F);

	__set_bit(KEY_GESTURE_POWER, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_UP, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_DOWN, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_LEFT, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_RIGHT, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_O, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_E, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_M, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_W, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_S, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_V, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_Z, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_C, idexvv->input->keybit);
	__set_bit(KEY_GESTURE_F, idexvv->input->keybit);

	/* register the input device to input sub-system */
	if (input_register_device(idexvv->input) < 0) {
		ipio_err("Failed to register touch input device\n");
		input_unregister_device(idexvv->input);
		input_free_device(idexvv->input);
	}
    ipio_info();
}

#if REGULATOR_POWER
void ilitek_plat_regulator_power_on(bool status)
{
	ipio_info("%s\n", status ? "POWER ON" : "POWER OFF");

	if (status) {
		if (idexvv->vdd) {
			if (regulator_enable(idexvv->vdd) < 0)
				ipio_err("regulator_enable VDD fail\n");
		}
		if (idexvv->vcc) {
			if (regulator_enable(idexvv->vcc) < 0)
				ipio_err("regulator_enable VCC fail\n");
		}
	} else {
		if (idexvv->vdd) {
			if (regulator_disable(idexvv->vdd) < 0)
				ipio_err("regulator_enable VDD fail\n");
		}
		if (idexvv->vcc) {
			if (regulator_disable(idexvv->vcc) < 0)
				ipio_err("regulator_enable VCC fail\n");
		}
	}
	atomic_set(&idexvv->ice_stat, DISABLE);
	mdelay(5);
}
#endif

#if REGULATOR_POWER
static void ilitek_plat_regulator_power_init(void)
{
	const char *vdd_name = "vdd";
	const char *vcc_name = "vcc";

	idexvv->vdd = regulator_get(idexvv->dev, vdd_name);
	if (ERR_ALLOC_MEM(idexvv->vdd)) {
		ipio_err("regulator_get VDD fail\n");
		idexvv->vdd = NULL;
	}
	if (regulator_set_voltage(idexvv->vdd, VDD_VOLTAGE, VDD_VOLTAGE) < 0)
		ipio_err("Failed to set VDD %d\n", VDD_VOLTAGE);

	idexvv->vcc = regulator_get(idexvv->dev, vcc_name);
	if (ERR_ALLOC_MEM(idexvv->vcc)) {
		ipio_err("regulator_get VCC fail.\n");
		idexvv->vcc = NULL;
	}
	if (regulator_set_voltage(idexvv->vcc, VCC_VOLTAGE, VCC_VOLTAGE) < 0)
		ipio_err("Failed to set VCC %d\n", VCC_VOLTAGE);

	ilitek_plat_regulator_power_on(true);
}
#endif

static int ilitek_plat_gpio_register(void)
{
	int ret = 0;
	u32 flag;
	struct device_node *dev_node = idexvv->dev->of_node;

	idexvv->tp_int = of_get_named_gpio_flags(dev_node, DTS_INT_GPIO, 0, &flag);
	idexvv->tp_rst = of_get_named_gpio_flags(dev_node, DTS_RESET_GPIO, 0, &flag); 
	ipio_info("TP INT: %d\n", idexvv->tp_int);
	ipio_info("TP RESET: %d\n", idexvv->tp_rst);

	if (!gpio_is_valid(idexvv->tp_int)) {
		ipio_err("Invalid INT gpio: %d\n", idexvv->tp_int);
		return -EBADR;
	}

	if (!gpio_is_valid(idexvv->tp_rst)) {
		ipio_err("Invalid RESET gpio: %d\n", idexvv->tp_rst);
		return -EBADR;
	}
	ret = gpio_request(idexvv->tp_int, "TP_INT");
	if (ret < 0) {
		ipio_err("Request IRQ GPIO failed, ret = %d\n", ret);
		gpio_free(idexvv->tp_int);
		ret = gpio_request(idexvv->tp_int, "TP_INT");
		if (ret < 0) {
			ipio_err("Retrying request INT GPIO still failed , ret = %d\n", ret);
			goto out;
		}
	}

	ret = gpio_request(idexvv->tp_rst, "TP_RESET");
	if (ret < 0) {
		ipio_err("Request RESET GPIO failed, ret = %d\n", ret);
		gpio_free(idexvv->tp_rst);
		ret = gpio_request(idexvv->tp_rst, "TP_RESET");
		if (ret < 0) {
			ipio_err("Retrying request RESET GPIO still failed , ret = %d\n", ret);
			goto out;
		}
	}

out:
	gpio_direction_input(idexvv->tp_int);

	return ret;
}

void ilitek_plat_irq_disable(void)
{
	unsigned long flag;

	spin_lock_irqsave(&idexvv->irq_spin, flag);

	if (atomic_read(&idexvv->irq_stat) == DISABLE)
		goto out;

	if (!idexvv->irq_num) {
		ipio_err("gpio_to_irq (%d) is incorrect\n", idexvv->irq_num);
		goto out;
	}

	disable_irq_nosync(idexvv->irq_num);
	atomic_set(&idexvv->irq_stat, DISABLE);
	ipio_debug("Disable irq success\n");

out:
	spin_unlock_irqrestore(&idexvv->irq_spin, flag);
}

void ilitek_plat_irq_enable(void)
{
	unsigned long flag;

	spin_lock_irqsave(&idexvv->irq_spin, flag);

	if (atomic_read(&idexvv->irq_stat) == ENABLE)
		goto out;

	if (!idexvv->irq_num) {
		ipio_err("gpio_to_irq (%d) is incorrect\n", idexvv->irq_num);
		goto out;
	}

	enable_irq(idexvv->irq_num);
	atomic_set(&idexvv->irq_stat, ENABLE);
	ipio_debug("Enable irq success\n");

out:
	spin_unlock_irqrestore(&idexvv->irq_spin, flag);
}
#if 1
static irqreturn_t ilitek_plat_isr_top_half(int irq, void *dev_id)
{
	if (irq != idexvv->irq_num) {
		ipio_err("Incorrect irq number (%d)\n", irq);
		return IRQ_NONE;
	}

	if (atomic_read(&idexvv->mp_int_check) == ENABLE) {
		atomic_set(&idexvv->mp_int_check, DISABLE);
		ipio_debug("interrupt for mp test, ignore\n");
		wake_up(&(idexvv->inq));
		return IRQ_HANDLED;
	}

	if (idexvv->prox_near) {
		ipio_info("Proximity event, ignore interrupt!\n");
		return IRQ_HANDLED;
	}

	ipio_debug("report: %d, rst: %d, fw: %d, switch: %d, mp: %d, sleep: %d, esd: %d\n",
			idexvv->report,
			atomic_read(&idexvv->tp_reset),
			atomic_read(&idexvv->fw_stat),
			atomic_read(&idexvv->tp_sw_mode),
			atomic_read(&idexvv->mp_stat),
			atomic_read(&idexvv->tp_sleep),
			atomic_read(&idexvv->esd_stat));

	if (!idexvv->report || atomic_read(&idexvv->tp_reset) ||
		atomic_read(&idexvv->fw_stat) || atomic_read(&idexvv->tp_sw_mode) ||
		atomic_read(&idexvv->mp_stat) || atomic_read(&idexvv->tp_sleep) ||
		atomic_read(&idexvv->esd_stat)) {
			ipio_debug("ignore interrupt !\n");
			return IRQ_HANDLED;
	}

	return IRQ_WAKE_THREAD;
}
#endif
static irqreturn_t ilitek_plat_isr_bottom_half(int irq, void *dev_id)
{
	if (mutex_is_locked(&idexvv->touch_mutex)) {
		ipio_debug("touch is locked, ignore\n");
		return IRQ_HANDLED;
	}
	mutex_lock(&idexvv->touch_mutex);
	ilitek_tddi_report_handler();
	mutex_unlock(&idexvv->touch_mutex);
	return IRQ_HANDLED;
}

void ilitek_plat_irq_unregister(void)
{
	devm_free_irq(idexvv->dev, idexvv->irq_num, NULL);
}

int ilitek_plat_irq_register(int type)
{
	int ret = 0;
	static bool get_irq_pin;

	atomic_set(&idexvv->irq_stat, DISABLE);

       ipio_info("idexvv->irq_num = %d , %d\n", get_irq_pin,idexvv->tp_int);
	if (get_irq_pin == false) {
             ipio_info("idexvv->irq_num = %d step in %d \n", get_irq_pin,idexvv->tp_int);
		idexvv->irq_num  = gpio_to_irq(idexvv->tp_int);
		get_irq_pin = true;
	}

	ipio_info("idexvv->irq_num = %d\n", idexvv->irq_num);
	ret = devm_request_threaded_irq(idexvv->dev, idexvv->irq_num,
				   ilitek_plat_isr_top_half,
				   ilitek_plat_isr_bottom_half,
				   type | IRQF_ONESHOT, "ilitek", NULL);

	if (type == IRQF_TRIGGER_FALLING)
		ipio_info("IRQ TYPE = IRQF_TRIGGER_FALLING\n");
	if (type == IRQF_TRIGGER_RISING)
		ipio_info("IRQ TYPE = IRQF_TRIGGER_RISING\n");

	if (ret != 0)
		ipio_err("Failed to register irq handler, irq = %d, ret = %d\n", idexvv->irq_num, ret);

	atomic_set(&idexvv->irq_stat, ENABLE);

	return ret;
}

#if defined(CONFIG_FB) || defined(CONFIG_DRM_MSM)
static int ilitek_plat_notifier_fb(struct notifier_block *self, unsigned long event, void *data)
{
	int *blank;
	struct fb_event *evdata = data;

	ipio_info("Notifier's event = %ld\n", event);

	/*
	 *	FB_EVENT_BLANK(0x09): A hardware display blank change occurred.
	 *	FB_EARLY_EVENT_BLANK(0x10): A hardware display blank early change occurred.
	 */
	if (evdata && evdata->data && event == ADF_EVENT_BLANK) {
		blank = evdata->data;
		switch (*blank) {

            case DRM_MODE_DPMS_OFF:
			if (ilitek_tddi_sleep_handler(TP_SUSPEND) < 0)
				ipio_err("TP suspend failed\n");
			break;

             case DRM_MODE_DPMS_ON:
			if (ilitek_tddi_sleep_handler(TP_RESUME) < 0)
					ipio_err("TP resume failed\n");
			break;
		default:
			ipio_err("Unknown event, blank = %d\n", *blank);
			break;
		}
	}
	return NOTIFY_OK;
}
#else
static void ilitek_plat_early_suspend(struct early_suspend *h)
{
	if (ilitek_tddi_sleep_handler(TP_SUSPEND) < 0)
		ipio_err("TP suspend failed\n");
}

static void ilitek_plat_late_resume(struct early_suspend *h)
{
	if (ilitek_tddi_sleep_handler(TP_RESUME) < 0)
		ipio_err("TP resume failed\n");
}
#endif

static void ilitek_plat_sleep_init(void)
{
#if defined(CONFIG_FB) || defined(CONFIG_DRM_MSM)
	ipio_info("Init notifier_fb struct\n");
	idexvv->notifier_fb.notifier_call = ilitek_plat_notifier_fb;
       idexvv->notifier_fb.priority = 1000;
#ifdef CONFIG_DRM_MSM
		if (msm_drm_register_client(&idexvv->notifier_fb)) {
			ipio_err("msm_drm_register_client Unable to register fb_notifier\n");
		}
#else
#if CONFIG_PLAT_SPRD
	if (adf_register_client(&idexvv->notifier_fb))
		ipio_err("Unable to register notifier_fb\n");
#else
	if (fb_register_client(&idexvv->notifier_fb))
		ipio_err("Unable to register notifier_fb\n");
#endif /* CONFIG_PLAT_SPRD */
#endif /* CONFIG_DRM_MSM */
#else
	ipio_info("Init eqarly_suspend struct\n");
	idexvv->early_suspend.suspend = ilitek_plat_early_suspend;
	idexvv->early_suspend.resume = ilitek_plat_late_resume;
	idexvv->early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1;
	register_early_suspend(&idexvv->early_suspend);
#endif
}

static int ilitek_plat_probe(void)
{
	ipio_info("platform probe\n");

#if REGULATOR_POWER
	ilitek_plat_regulator_power_init();
#endif
	if (ilitek_plat_gpio_register() < 0)
		ipio_err("Register gpio failed\n");

	if (ilitek_tddi_init() < 0) {
             //ilitek_tddi_dev_remove();
		ipio_err("platform probe failed\n");
		return -ENODEV;
	}

	ilitek_plat_irq_register(idexvv->irq_tirgger_type);
	ilitek_plat_sleep_init();
    
	return 0;
}

static int ilitek_plat_remove(void)
{
	ipio_info("remove plat dev\n");
	ilitek_tddi_dev_remove();
	return 0;
}

static const struct of_device_id tp_match_table[] = {
	{.compatible = DTS_OF_NAME},
	{},
};

static struct ilitek_hwif_info hwif = {
	.bus_type = TDDI_INTERFACE,
	.plat_type = TP_PLAT_QCOM,
	.owner = THIS_MODULE,
	.name = TDDI_DEV_ID,
	.of_match_table = of_match_ptr(tp_match_table),
	.plat_probe = ilitek_plat_probe,
	.plat_remove = ilitek_plat_remove,
};

static int __init ilitek_plat_dev_init(void)
{
	ipio_info("ILITEK TP driver init for QCOM zx step 0\n");
	if (ilitek_tddi_dev_init(&hwif) < 0) {
		ipio_err("Failed to register i2c/spi bus driver\n");
             ipio_info("ILITEK TP driver init for QCOM zx step 1\n");
		return -ENODEV;
	}
     ipio_info("ILITEK TP driver init for QCOM zx step2\n");
	return 0;
}

static void __exit ilitek_plat_dev_exit(void)
{
	ipio_info("remove plat dev\n");
	ilitek_tddi_dev_remove();
}

module_init(ilitek_plat_dev_init);
module_exit(ilitek_plat_dev_exit);
MODULE_AUTHOR("ILITEK");
MODULE_LICENSE("GPL");
