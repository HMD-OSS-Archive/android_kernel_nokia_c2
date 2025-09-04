/*
 * Copyright (C) 2015-2016 Spreadtrum Communications Inc.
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

#include <linux/device.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/gpio.h>
#include <linux/platform_device.h>
#include <linux/vmalloc.h>
#include <linux/slab.h>
#include <linux/delay.h>

#include "flash_drv.h"

// #define CONFIG_MAIN_FLASH_NO_MULTI_LEVEL // main flash highest only, NOT 8 level

#define FLASH_DRIVER_NAME "flash-wd3124da"
#define FLASH_GPIO_MAX 2

enum {
    GPIO_CHIP_EN,       // 12
    GPIO_HIGH_LIGHT,    // 13
};

struct flash_driver_data {
	int gpio_tab[FLASH_GPIO_MAX]; // 12:torch 13: flash
	u32 torch_led_index;
};

static const char *const flash_gpio_names[FLASH_GPIO_MAX] = {
    "flash-torch-en-gpios", /* 12  for torch/flash mode */
    "flash-en-gpios",       /* 13  for enable ic pin */
};

static int s_g_iPreIdx = 0;
static int s_g_iHighIdx = 0;


static int sprd_flash_wd3124da_init(void *drvd)
{
	int ret = 0;
	struct flash_driver_data *drv_data = (struct flash_driver_data *)drvd;

	if (!drv_data)
		return -EFAULT;

	return ret;
}

static int sprd_flash_wd3124da_deinit(void *drvd)
{
	int ret = 0;
	struct flash_driver_data *drv_data = (struct flash_driver_data *)drvd;

	if (!drv_data)
		return -EFAULT;

	return ret;
}

static int sprd_flash_wd3124da_open_torch(void *drvd, uint8_t idx)
{
	int ret = 0;
	int gpio_id = 0;
	struct flash_driver_data *drv_data = (struct flash_driver_data *)drvd;

	if (!drv_data)
		return -EFAULT;

    if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_HIGH_LIGHT];
        if (gpio_is_valid(gpio_id)) {
            ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
            printk("hjdflash3124, %s: %d, gpio_id=%d ret=%d \n", __func__, __LINE__, gpio_id, ret);
        }
    }
    
	idx = drv_data->torch_led_index;
	if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_CHIP_EN];
		if (gpio_is_valid(gpio_id)) {
			ret = gpio_direction_output(gpio_id, SPRD_FLASH_ON);
			if (ret)
				goto exit;
		}
	}
exit:
	return ret;
}

static int sprd_flash_wd3124da_close_torch(void *drvd, uint8_t idx)
{
	int ret = 0;
	int gpio_id = 0;
	struct flash_driver_data *drv_data = (struct flash_driver_data *)drvd;

	if (!drv_data)
		return -EFAULT;

    if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_HIGH_LIGHT];
        if (gpio_is_valid(gpio_id)) {
            ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
            printk("hjdflash3124, %s: %d, gpio_id=%d ret=%d \n", __func__, __LINE__, gpio_id, ret);
        }
    }

	idx = drv_data->torch_led_index;
	if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_CHIP_EN];
		if (gpio_is_valid(gpio_id)) {
			ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
			if (ret)
				goto exit;
		}
	}
exit:
	return ret;
}


static int sprd_flash_wd3124da_open_pwm(void *drvd, uint8_t idx, int level)
{
	int ret = 0;
	int pwm = 16; // 9=100% ... 16=30%
	int gpio_id = 0;
	struct flash_driver_data *drv_data = (struct flash_driver_data *)drvd;

	if (!drv_data)
		return -EFAULT;

    pwm = 16 - level; // level=[0, 7], pwm=[16, 9]
    printk("hjdflash3124, %s: %d, level=%d pwm=%d open_pwm \n", __func__, __LINE__, level, pwm);

    if (pwm < 9) {
        pwm = 9;
        printk("hjdflash3124, %s: %d, level=%d pwm=%d open_pwm, OMG! 9  \n", __func__, __LINE__, level, pwm);
    }
    else if (pwm > 16) {
        pwm = 16;
        printk("hjdflash3124, %s: %d, level=%d pwm=%d open_pwm, OMG! 16 \n", __func__, __LINE__, level, pwm);
    }


    if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_HIGH_LIGHT];
        if (gpio_is_valid(gpio_id)) {
            ret = gpio_direction_output(gpio_id, SPRD_FLASH_ON);
            printk("hjdflash3124, %s: %d, gpio_id=%d ret=%d SPRD_FLASH_ON\n", __func__, __LINE__, gpio_id, ret);
        }
    }

    if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_CHIP_EN];
        if (gpio_is_valid(gpio_id)) {
            int  i = 0;

            ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
            udelay(1000);

            printk(KERN_ERR" ######################  hjdlev, %s: %d, pwm=%d ########################## \n", __func__, __LINE__, pwm);
            for (i=0; i < pwm; i++) {
                ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
                udelay(2);
                ret = gpio_direction_output(gpio_id, SPRD_FLASH_ON);
                udelay(2);
            }            
        }
	}

	return ret;
}


static int sprd_flash_wd3124da_open_preflash(void *drvd, uint8_t idx)
{
	int ret = 0;
	struct flash_driver_data *drv_data = (struct flash_driver_data *)drvd;

	if (!drv_data)
		return -EFAULT;
#if 0
    if (SPRD_FLASH_LED0 & idx) {
       
        printk("hjdlev, %s: %d, s_g_iPreIdx=%d \n", __func__, __LINE__, s_g_iPreIdx);
        ret = sprd_flash_wd3124da_open_pwm(drv_data, idx, 0); // s_g_iPreIdx-->0, for only level 26?
    }
#else
    if (SPRD_FLASH_LED0 & idx) {
        int gpio_id = drv_data->gpio_tab[GPIO_HIGH_LIGHT];
        if (gpio_is_valid(gpio_id)) {
            ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
            printk("hjdflash3124, %s: %d, gpio_id=%d ret=%d \n", __func__, __LINE__, gpio_id, ret);
        }
    }

	if (SPRD_FLASH_LED0 & idx) {
        int gpio_id = drv_data->gpio_tab[GPIO_CHIP_EN];
		if (gpio_is_valid(gpio_id)) {
			ret = gpio_direction_output(gpio_id, SPRD_FLASH_ON);
			if (ret)
				goto exit;
		}
	}
exit:
#endif

	return ret;
}

static int sprd_flash_wd3124da_close_preflash(void *drvd, uint8_t idx)
{
	int ret = 0;
	int gpio_id = 0;
	struct flash_driver_data *drv_data = (struct flash_driver_data *)drvd;

	if (!drv_data)
		return -EFAULT;

    if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_HIGH_LIGHT];
        if (gpio_is_valid(gpio_id)) {
            ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
            printk("hjdflash3124, %s: %d, gpio_id=%d ret=%d \n", __func__, __LINE__, gpio_id, ret);
        }
    }

	if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_CHIP_EN];
		if (gpio_is_valid(gpio_id)) {
			ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
			if (ret)
				goto exit;
		}
	}
exit:
	return ret;
}

static int sprd_flash_wd3124da_open_highlight(void *drvd, uint8_t idx)
{
	int ret = 0;
	struct flash_driver_data *drv_data = (struct flash_driver_data *)drvd;

	if (!drv_data)
		return -EFAULT;
    
#ifndef CONFIG_MAIN_FLASH_NO_MULTI_LEVEL
	if (SPRD_FLASH_LED0 & idx) {
        ret = sprd_flash_wd3124da_open_pwm(drv_data, idx, s_g_iHighIdx);
        printk(KERN_ERR"*************  hjdlev, %s: %d, s_g_iHighIdx=%d ***********************\n", __func__, __LINE__, s_g_iHighIdx);
	}
#else
	if (SPRD_FLASH_LED0 & idx) {
        printk("hjdlev, %s: %d, highest level 7 \n", __func__, __LINE__);
        ret = sprd_flash_wd3124da_open_pwm(drv_data, idx, 7);
	}
#endif

	return ret;
}

static int sprd_flash_wd3124da_close_highlight(void *drvd, uint8_t idx)
{
	int ret = 0;
	int gpio_id = 0;
	struct flash_driver_data *drv_data = (struct flash_driver_data *)drvd;

	if (!drv_data)
		return -EFAULT;

    if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_HIGH_LIGHT];
        if (gpio_is_valid(gpio_id)) {
            ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
            printk("hjdflash3124, %s: %d, gpio_id=%d ret=%d \n", __func__, __LINE__, gpio_id, ret);
        }
    }

	idx = drv_data->torch_led_index;
	if (SPRD_FLASH_LED0 & idx) {
        gpio_id = drv_data->gpio_tab[GPIO_CHIP_EN];
		if (gpio_is_valid(gpio_id)) {
			ret = gpio_direction_output(gpio_id, SPRD_FLASH_OFF);
			if (ret)
				goto exit;
		}
	}
exit:
	return ret;
}


static int sprd_flash_wd3124da_cfg_value_preflash(void *drvd, uint8_t idx,
				struct sprd_flash_element *element) {
	int ret = 0;

    if (SPRD_FLASH_LED0 & idx) {
        s_g_iPreIdx= element->index; // 
        printk("hjdlev, %s: %d, s_g_iPreIdx=%d \n", __func__, __LINE__, s_g_iPreIdx);
    }
    
	return ret;
}

static int sprd_flash_wd3124da_cfg_value_highlight(void *drvd, uint8_t idx,
				struct sprd_flash_element *element) {
	int ret = 0;
    
    if (SPRD_FLASH_LED0 & idx) {
        s_g_iHighIdx= element->index; // 
        printk(KERN_ERR"hjdlev, %s: %d, s_g_iHighIdx=%d \n", __func__, __LINE__, s_g_iHighIdx);
    }

	return ret;
}

static const struct of_device_id wd3124da_flash_of_match_table[] = {
	{.compatible = "sprd,flash-wd3124da"},
};

static const struct sprd_flash_driver_ops flash_gpio_ops = {
	.open_torch = sprd_flash_wd3124da_open_torch,
	.close_torch = sprd_flash_wd3124da_close_torch,
	.open_preflash = sprd_flash_wd3124da_open_preflash,
	.close_preflash = sprd_flash_wd3124da_close_preflash,
	.open_highlight = sprd_flash_wd3124da_open_highlight,
	.close_highlight = sprd_flash_wd3124da_close_highlight,
	.cfg_value_preflash = sprd_flash_wd3124da_cfg_value_preflash,
	.cfg_value_highlight = sprd_flash_wd3124da_cfg_value_highlight,
};

static int sprd_flash_wd3124da_probe(struct platform_device *pdev)
{
	int ret = 0;
	u32 gpio_node = 0;
	struct flash_driver_data *drv_data = NULL;
	int gpio[FLASH_GPIO_MAX];
	int j;

	if (IS_ERR_OR_NULL(pdev))
		return -EINVAL;

	if (!pdev->dev.of_node) {
		pr_err("no device node %s", __func__);
		return -ENODEV;
	}
	pr_info("flash-wd3124da probe\n");

	ret = of_property_read_u32(pdev->dev.of_node,
						"flash-ic", &gpio_node);
	if (ret) {
		pr_err("no gpio flash\n");
		return -ENODEV;
	}

	drv_data = devm_kzalloc(&pdev->dev, sizeof(*drv_data), GFP_KERNEL);
	if (!drv_data)
		return -ENOMEM;

	pdev->dev.platform_data = (void *)drv_data;

	ret = of_property_read_u32(pdev->dev.of_node,
				"torch-led-idx", &drv_data->torch_led_index);
	if (ret)
		drv_data->torch_led_index = SPRD_FLASH_LED0;

	for (j = 0; j < FLASH_GPIO_MAX; j++) {
		gpio[j] = of_get_named_gpio(pdev->dev.of_node,
						flash_gpio_names[j], 0);

        printk("hjdflash3124, %s: %d in, gpio[%d]=%d \n", __func__, __LINE__, j, gpio[j]);        
		if (gpio_is_valid(gpio[j])) {
			ret = devm_gpio_request(&pdev->dev,
						gpio[j],
						flash_gpio_names[j]);

			if (ret) {
				pr_err("flash gpio err\n");
				goto exit;
			}

			ret = gpio_direction_output(gpio[j], SPRD_FLASH_OFF);

			if (ret) {
				pr_err("flash gpio output err\n");
				goto exit;
			}
		}
	}

	memcpy((void *)drv_data->gpio_tab, (void *)gpio, sizeof(gpio));

	ret = sprd_flash_wd3124da_init(drv_data);
	if (ret)
		goto exit;
	ret = sprd_flash_register(&flash_gpio_ops, drv_data, SPRD_FLASH_REAR);

exit:
	return ret;
}

static int sprd_flash_wd3124da_remove(struct platform_device *pdev)
{
	int ret = 0;

	ret = sprd_flash_wd3124da_deinit(pdev->dev.platform_data);

	return ret;
}

static struct platform_driver sprd_flash_wd3124da_driver = {
	.probe = sprd_flash_wd3124da_probe,
	.remove = sprd_flash_wd3124da_remove,
	.driver = {
		.name = FLASH_DRIVER_NAME,
		.of_match_table = of_match_ptr(wd3124da_flash_of_match_table),
	},
};

module_platform_driver(sprd_flash_wd3124da_driver);
