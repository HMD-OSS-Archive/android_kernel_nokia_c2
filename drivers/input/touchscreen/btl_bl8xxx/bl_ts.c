/*
 * BetterLife touch screen driver
 *
 * Copyright (C) 2014 BetterLife Corporation.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 *
 */

#include <linux/kernel.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/module.h>
#include <linux/version.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <asm/uaccess.h>
#include <linux/uaccess.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/gpio.h>
#include <linux/sched.h>
#include <linux/kthread.h>

#include <linux/of_gpio.h>
#include <linux/of_device.h>
#include <linux/of_address.h>
// #include <mach/irqs.h>
//#include <mach/hardware.h>
#include <linux/ioport.h>
#include <asm/irq.h>
#include <linux/io.h>
#include <linux/gpio.h>
#include <linux/regulator/consumer.h>
#include <video/adf_notifier.h>
#include <linux/suspend.h>

#if(defined(CONFIG_I2C_SPRD) ||defined(CONFIG_I2C_SPRD_V1))
//#include <soc/sprd/i2c-sprd.h>
#endif

//#include <soc/sprd/pinmap.h>
#include <linux/slab.h>

#include <linux/proc_fs.h>
#ifdef CONFIG_TINNO_PRODUCT_INFO
#include <dev_info.h>
#endif

#include "bl_ts.h"
#include "bl_chip.h"
//#include "bl_fw.h"

#define MODE_SUSPEND_NORMAL	(1) 
#define MODE_SUSPEND_PROXY	(2) 
 
int tp_flag = 0;
int g_proxy_need_resend=0;
int g_suspend_mode = 0;
#ifdef BL_ESD_PROTECT
//static int gesture_num = 0;
//static int i2c_read_error_num = 0;
static int esd_reset_num_0x99 = 0;
static int esd_reset_num_0x97 = 0;

static volatile int recovery_count = 0;
static volatile int recovery_count_int = 0;
//static volatile	int int_num = 0;
//static volatile	int int_num_after = 0;
//static volatile int esd_int_flag = 0;
static u8 run_num = 0;

static struct delayed_work bl_esd_check_work;
static struct workqueue_struct * bl_esd_check_workqueue = NULL;
//static struct timer_list key_timer;
//atomic_t report_timeout;
static void bl_esd_check_func(struct work_struct *);
static u32 reg_value_F9_pre = 0xFFFF;
static int esd_mode_kernel_flag = 0;
static volatile int reg_value = 0;
void bl_recovery_reset(void);
void bl_recovery_reset_poweroff(void);
void bl_esd_switch(struct i2c_client *client, s32 on);
#endif


#ifdef BTL_CTP_PROXIMITY_SENSOR
#include <linux/miscdevice.h>
#include <linux/types.h>
#include <linux/ioctl.h>
#include <linux/module.h>
#include <linux/interrupt.h>
#include <asm/uaccess.h>

static int PROXIMITY_STATE = 0;
static int call_flag = 0;
static int call_flag_retry = 0;
static int bl_ps_opened = 0;
static int TP_face_mode_switch(int on);
struct input_dev *ps_input_dev; 
static atomic_t bl_ps_flag;
#endif

#define	TS_THREAD_PRIO	90

#ifdef HAVE_TOUCH_KEY
static unsigned short vkeys_code[] = VKEYS_CODE;
static int vkeys_dim[][4] = VKEYS_DIM;
#endif


static DECLARE_WAIT_QUEUE_HEAD(waiter);
static unsigned char thread_syn_flag =0;
//static volatile unsigned char thread_running_flag =0;


//static unsigned int debug_info = 0;
//static unsigned int i2c_detect_count =0;



//#define DEBUG_SET_BIT(n)	debug_info |=(1<<n)	

struct ts_info	gbl_ts;
struct ts_info	*bl_ts = &gbl_ts;


static struct i2c_device_id bl_ts_id[] = {
	{ DRIVER_NAME, 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c,bl_ts_id);



static void bl_ts_wakeup(void);
//static void bl_ts_reset(void);

#ifdef TOUCH_VIRTUAL_KEYS
static void bl_ts_virtual_keys_init(void);
#endif


#ifdef	BL_CTP_GESTURE_ENABLE

 int bl_ts_gesture_init(struct ts_info *ts_data)
{
	struct i2c_client *client_gesture;
	struct input_dev *input_dev; 
	
	client_gesture = ts_data->driver.client;
	input_dev = ts_data->driver.input_dev;
	DEBUG();
	input_set_capability(input_dev, EV_KEY, KEY_POWER);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_U);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_UP);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_DOWN);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_LEFT);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_RIGHT);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_O);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_E);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_M);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_W);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_S);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_V);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_C);
	input_set_capability(input_dev, EV_KEY, BL_KEY_GESTURE_Z);
	__set_bit(BL_KEY_GESTURE_U, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_UP, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_DOWN, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_LEFT, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_RIGHT, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_O, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_E, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_M, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_W, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_S, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_V, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_C, input_dev->keybit);
	__set_bit(BL_KEY_GESTURE_Z, input_dev->keybit);
	return 0;
}
static void bl_ts_gesture_report(struct input_dev *input_dev, int gesture_id)
{
    int gesture;
	if(0 == gesture_id) return;
    //BTL_DEBUG("btl gesture_id==0x%x ", gesture_id);
    switch (gesture_id) {
    case BL_U_LEFT:
        gesture = BL_KEY_GESTURE_U;
        break;
	case BL_U_RIGHT:
        gesture = BL_KEY_GESTURE_U;
        break;
	case BL_U_UP:
        gesture = BL_KEY_GESTURE_U;
        break;
	case BL_U_DOWN:
        gesture = BL_KEY_GESTURE_U;
        break;
    case BL_MOVE_UP:
        gesture = BL_KEY_GESTURE_UP;
        break;
    case BL_MOVE_DOWN:
        gesture = BL_KEY_GESTURE_DOWN;
        break;
    case BL_MOVE_LEFT:
        gesture = BL_KEY_GESTURE_LEFT;
        break;
    case BL_MOVE_RIGHT:
        gesture = BL_KEY_GESTURE_RIGHT;
        break;
    case BL_O_GEST:
        gesture = BL_KEY_GESTURE_O;
        break;
    case BL_E_GEST:
        gesture = BL_KEY_GESTURE_E;
        break;
    case BL_M_GEST:
        gesture = BL_KEY_GESTURE_M;
        break;
    case BL_W_GEST:
        gesture = BL_KEY_GESTURE_W;
        break;
    case BL_S_GEST:
        gesture = BL_KEY_GESTURE_S;
        break;
    case BL_V_LEFT:
        gesture = BL_KEY_GESTURE_V;
        break;
    case BL_V_UP:
        gesture = BL_KEY_GESTURE_V;
        break;
    case BL_V_DOWN:
        gesture = BL_KEY_GESTURE_V;
        break;
    case BL_V_RIGHT:
        gesture = BL_KEY_GESTURE_V;
        break;
    case BL_C_GEST:
        gesture = BL_KEY_GESTURE_C;
        break;
    case BL_Z_GEST:
        gesture = BL_KEY_GESTURE_Z;
        break;
    default:
        gesture = -1;
        break;
    }
	
    /* report event key */
    if (gesture != -1)
	{
        //BTL_DEBUG("btl Gesture Code=0x%x", gesture);
        input_report_key(input_dev, gesture, 1);
        input_sync(input_dev);
        input_report_key(input_dev, gesture, 0);
        input_sync(input_dev);
    }
}
#endif
// ****************************************************************************
// Function declaration
// ****************************************************************************

#ifdef CONFIG_OF
static int btl_parse_dt(struct device *dev, struct ts_info *ts)
{
        //u32 gpio_flags_tmp;
        int ret;
        //u32 data[12] = {0};
        u32 reset_gpio_flags;
        u32 irq_gpio_flags;
        struct device_node *np = dev->of_node;
        BTL_DEBUG("___btl_parse dt___\n");
        //DEBUG_SET_BIT(1);
        /* reset, irq gpio info */
        ts->config_info.wakeup_gpio = of_get_named_gpio_flags(np, "btl,reset-gpio",0, &reset_gpio_flags);
        if (ts->config_info.wakeup_gpio < 0)
            return ts->config_info.wakeup_gpio;

        ts->config_info.irq_gpio = of_get_named_gpio_flags(np, "btl,irq-gpio",0, &irq_gpio_flags);   
        if (ts->config_info.irq_gpio < 0)
            return ts->config_info.irq_gpio;

        ts->have_virtualkey = of_property_read_bool(np, "betterlife,have_virtualkey");
        if(ts->virtualkeys)
        {
            ret = of_property_read_u32_array(np, "betterlife,virtualkeys", ts->virtualkeys, 12);
            if(ret)
                BTL_DEBUG("virtualkeys undefined!");
        }
        return ret;
}
#else
        static int btl_parse_dt(struct device *dev, struct ts_info *ts)
        {
    //DEBUG_SET_BIT(2);
        	    return -ENODEV;
        }
#endif /*CONFIG_OF */

/*
static int bl_i2c_read_reg(struct i2c_client *client,char reg)
{
	int ret = 0;
	char tmp[1];
	tmp[0] = reg;

	ret = i2c_master_send(client, tmp, 0x01);
	if (ret <= 0) {
		printk("bl_i2c_read_reg 1 ret=%x\n", ret);
		goto EXIT_ERR;
	}

	ret = i2c_master_recv(client, tmp, 0x01);
	if (ret <= 0) {
		printk("bl_i2c_read_reg 2 ret=%d\n", ret);
		goto EXIT_ERR;
	}

	printk("bl_i2c_read_reg reg[0x%x]=%x", reg, tmp[0]);
	return tmp[0] ;

EXIT_ERR:
	printk("bl_i2c_read_reg fail\n");
	
	return ret;
}
*/
int bl_i2c_rxdata(struct i2c_client *client,char *rxdata, int length)
{
	int ret = 0;

	struct i2c_msg msgs[] = {
		{
			.addr	= client->addr,
			.flags	= 0,
			.len	= 1,
			.buf	= rxdata,
		},
		{
			.addr	= client->addr,
			.flags	= I2C_M_RD,
			.len	= length,
			.buf	= rxdata,
		},
	};

	if (i2c_transfer(client->adapter, msgs, 2) < 0) {
		ret = -EIO;
		pr_err("msg %s i2c read error: %d\n", __func__, ret);
	}

	return ret;
}

static int bl_i2c_txdata(struct i2c_client *client,char *txdata, int length)
{
	int ret = 0;

	struct i2c_msg msg[] = {
		{
			.addr	= client->addr,
			.flags	= 0,
			.len	= length,
			.buf	= txdata,
		},
	};

	if (i2c_transfer(client->adapter, msg, 1) < 0) {
		ret = -EIO;
		pr_err("%s i2c write error: %d\n", __func__, ret);
	}

	return ret;
}

/***********************************************************************************************
Name	:	bl_write_reg

Input	:	addr -- address
                para -- parameter

Output	:

function:	write register of bl ic

***********************************************************************************************/
static int bl_write_reg(struct i2c_client *client,u8 addr, u8 para)
{
	u8 buf[3];
	int ret = -1;

	buf[0] = addr;
	buf[1] = para;
	ret = bl_i2c_txdata(client,buf, 2);
	if (ret < 0) {
		pr_err("write reg failed! %#x ret: %d", buf[0], ret);
		return -1;
	}

	return 0;
}

/***********************************************************************************************
Name	:	bl_read_reg

Input	:	addr
                pdata

Output	:

function:	read register of bl ic

***********************************************************************************************/
static int bl_read_reg(struct i2c_client *client,u8 reg_addr, u8 *pdata)
{
	int ret = 0;
	u8 buf[2] = {reg_addr, 0};

	struct i2c_msg msgs[] = {
		{
			.addr	= client->addr,
			.flags	= 0,
			.len	= 1,
			.buf	= buf,
		},
		{
			.addr	= client->addr,
			.flags	= I2C_M_RD,
			.len	= 1,
			.buf	= buf+1,
		},
	};

	if (i2c_transfer(client->adapter, msgs, 2) < 0) {
		ret = -EIO;
		pr_err("msg %s i2c read error: %d\n", __func__, ret);
	}

	*pdata = buf[1];
	return ret;
}

#ifdef	BL_CTP_CHECK_IC_READY
static int bl_check_ic_ready(void)
{
	int  retry = 3;
	int  value = 0xff;
	int  ret = 1;

	mdelay(5);
	while(retry--)
	{
		ret = bl_read_reg(bl_ts->driver.client, 0x01, &value);
		
		if(ret < 0 || value == 0x01 || value == 0x99){		
			BTL_DEBUG("bl_check_ic_ready error retry=%d \n", retry);
		}else{
			BTL_DEBUG("bl_check_ic_ready ok retry=%d \n", retry);
			break;
		}
		
		mdelay(20);
	}
		
	if(ret < 0 || value == 0x01 || value == 0x99)
	{
		retry = 3;
		while(retry--)
		{
			bl_ts_wakeup();
			
			ret = bl_read_reg(bl_ts->driver.client, 0x01, &value);
		
			if(ret < 0 || value == 0x01 || value == 0x99){		
				BTL_DEBUG("bl_check_ic_ready wakeup retry=%d \n", retry);
			}else{
				BTL_DEBUG("bl_check_ic_ready wakeup ok retry=%d \n", retry);
				break;
			}
		
			mdelay(20);
		}
	}
	
	return ret;
}
#endif

void bl_i2c_lock(int enable)
{

	if(enable)
		mutex_lock(&bl_ts->i2c_lock);
	else
		mutex_unlock(&bl_ts->i2c_lock);
}
/*
static int btl_power_init(struct ts_info *ts)
{
	int ret;

	ts->avdd = regulator_get(&ts->driver.client->dev, "avdd");
	if (IS_ERR(ts->avdd)) {
		ret = PTR_ERR(ts->avdd);
		dev_info(&ts->driver.client->dev,"Regulator get failed avdd ret=%d\n", ret);
	}

	ts->vdd = regulator_get(&ts->driver.client->dev, "vdd");
	if (IS_ERR(ts->vdd)) {
		ret = PTR_ERR(ts->vdd);
		dev_info(&ts->driver.client->dev,"Regulator get failed vdd ret=%d\n", ret);
	}

	ts->vcc_i2c = regulator_get(&ts->driver.client->dev, "vcc_i2c");
	if (IS_ERR(ts->vcc_i2c)) {
		ret = PTR_ERR(ts->vcc_i2c);
		dev_info(&ts->driver.client->dev,"Regulator get failed vcc_i2c ret=%d\n", ret);
	}

	return 0;
	
}
*/
/*
static int btl_power_deinit(struct ts_info *ts)
{
	regulator_put(ts->vdd);
	regulator_put(ts->vcc_i2c);
	regulator_put(ts->avdd);

	return 0;
}
*/
#if 0
static int reg_set_optimum_mode_check(struct regulator *reg, int load_uA)
{
	return (regulator_count_voltages(reg) > 0) ?
		regulator_set_optimum_mode(reg, load_uA) : 0;
}

static int btl_power_off(struct ts_info *ts)
{
	int ret;

	if (!ts->power_on) {
		dev_info(&ts->driver.client->dev,
				"Device already power off\n");
		return 0;
	}

	if (!IS_ERR(ts->vcc_i2c)) {

		ret = regulator_set_voltage(ts->vcc_i2c, 0, BTL_I2C_VTG_MAX_UV);
		if (ret < 0)
			dev_err(&ts->driver.client->dev, "Regulator vcc_i2c set_vtg failed ret=%d\n",ret);

		ret = regulator_disable(ts->vcc_i2c);
		if (ret)
			dev_err(&ts->driver.client->dev, "Regulator vcc_i2c disable failed ret=%d\n",ret);
	}

	if (!IS_ERR(ts->vdd)) {
		ret = regulator_set_voltage(ts->vdd, 0, BTL_VTG_MAX_UV);
		if (ret < 0)
			dev_err(&ts->driver.client->dev,"Regulator vdd set_vtg failed ret=%d\n", ret);

		ret = regulator_disable(ts->vdd);
		if (ret)
			dev_err(&ts->driver.client->dev,"Regulator vdd disable failed ret=%d\n", ret);
	}

	if (!IS_ERR(ts->avdd)) {
		ret = regulator_disable(ts->avdd);
		if (ret)
			dev_err(&ts->driver.client->dev,"Regulator avdd disable failed ret=%d\n", ret);
	}

	ts->power_on = false;
	return 0;
}


static int btl_power_on(struct ts_info *ts)
{
	int ret;

	if (ts->power_on) {
		dev_info(&ts->driver.client->dev,"Device already power on\n");
		//goto power_off;
		return 0;
	}

	if (!IS_ERR(ts->vdd)) {
		ret = regulator_set_voltage(ts->vdd, BTL_VTG_MIN_UV, BTL_VTG_MAX_UV);
		if (ret) {
			dev_err(&ts->driver.client->dev,"Regulator set_vtg failed vdd ret=%d\n", ret);
			goto err_set_vtg_vdd;
		}

		ret = reg_set_optimum_mode_check(ts->vdd, BTL_VDD_LOAD_MAX_UA);
		if (ret < 0) {
			dev_err(&ts->driver.client->dev,"Regulator vdd set_opt failed rc=%d\n", ret);
			goto err_set_opt_vdd;
		}

		ret = regulator_enable(ts->vdd);
		if (ret) {
			dev_err(&ts->driver.client->dev,"Regulator vdd enable failed ret=%d\n", ret);
			goto err_enable_vdd;
		}
	}

        if (!IS_ERR(ts->vcc_i2c)) {
		ret = regulator_set_voltage(ts->vcc_i2c, BTL_I2C_VTG_MIN_UV, BTL_I2C_VTG_MAX_UV);
		if (ret) {
			dev_err(&ts->driver.client->dev, "Regulator set_vtg failed vcc_i2c ret=%d\n",ret);
			goto err_set_vtg_vcc_i2c;
		}

		ret = reg_set_optimum_mode_check(ts->vcc_i2c,BTL_VIO_LOAD_MAX_UA);
		if (ret < 0) {
			dev_err(&ts->driver.client->dev,"Regulator vcc_i2c set_opt failed rc=%d\n",ret);
			goto err_set_opt_vcc_i2c;
		}

		ret = regulator_enable(ts->vcc_i2c);
		if (ret) {
			dev_err(&ts->driver.client->dev, "Regulator vcc_i2c enable failed ret=%d\n",ret);
			regulator_disable(ts->vdd);
			goto err_enable_vcc_i2c;
		}
	}

	ts->power_on = true;
	//mdelay(150);
	return 0;

//power_off:
	//gsl_power_off(ts);
	//return ret;

err_enable_vcc_i2c:
err_set_opt_vcc_i2c:
	if (!IS_ERR(ts->vcc_i2c))
		regulator_set_voltage(ts->vcc_i2c, 0, BTL_I2C_VTG_MAX_UV);

err_set_vtg_vcc_i2c:
	if (!IS_ERR(ts->vdd))
		regulator_disable(ts->vdd);

err_enable_vdd:
err_set_opt_vdd:
	if (!IS_ERR(ts->vdd))
		regulator_set_voltage(ts->vdd, 0, BTL_VTG_MAX_UV);

err_set_vtg_vdd:
	ts->power_on = false;
	return ret;
}
#endif



static int bl_ts_config(struct ts_info *ts)
{
	int err;
	
	DEBUG();
	err = btl_parse_dt(&ts->driver.client->dev,ts);
	if(err)
	{
		BTL_DEBUG("___btl_parse_dt_fail___\n");
	}
    
      #ifdef BL_POWER_ON
	ts->vdd = regulator_get(&ts->driver.client->dev, ts->vdd_name);
	if (IS_ERR(ts->avdd)) {
		err = PTR_ERR(ts->avdd);
		dev_info(&ts->driver.client->dev,"Regulator get failed avdd ret=%d\n", err);
	}
	
	if(!strcmp(ts->vdd_name,"vdd18"))
		regulator_set_voltage(ts->vdd,1800000,1800000);

	if(!strcmp(ts->vdd_name,"vdd28"))
		regulator_set_voltage(ts->vdd, 2800000, 2800000);
		//regulator_enable(ts->vdd);
      #endif
	
	/* ts config */
	//bl_ts->config_info.i2c_bus_number = I2C_BUS_NUM;
	ts->config_info.max_point_number = MAX_POINT_NUM;
	ts->config_info.max_x_res	= MAX_X_RES;
	ts->config_info.max_y_res	= MAX_Y_RES;
	//ts->config_info.irq_gpio   	= IRQ_GPIO;
	//ts->config_info.wakeup_gpio	= WAKEUP_GPIO;
	#if(TS_CHIP == BL8XXX_60)
	err = gpio_request(ts->config_info.wakeup_gpio, "bl_wakeup_gpio");
	if ( err ) {
		//printk("Jason debug : %s failed, line = %d\n",__func__,__LINE__);
		return -EIO;
	}
	
	err = gpio_request(ts->config_info.irq_gpio, "bl_irq_gpio");
	if ( err ) {
		//printk("Jason debug : %s failed, line = %d\n",__func__,__LINE__);	
		gpio_free(ts->config_info.wakeup_gpio);
		return -EIO;
	}
	#else

	err = gpio_request(ts->config_info.wakeup_gpio, "ts_rst_pin");
	if ( err ) {
		//printk("Jason debug : %s failed, line = %d\n",__func__,__LINE__);	
		return -EIO;
	}
	err = gpio_request(ts->config_info.irq_gpio, "ts_irq_pin");
	if ( err ) {
		//printk("Jason debug : %s failed, line = %d\n",__func__,__LINE__);
		//gpio_free(ts->config_info.wakeup_gpio);
		return -EIO;
	}
	#endif
	ts->config_info.irq_number = gpio_to_irq(ts->config_info.irq_gpio);
	gpio_direction_output(ts->config_info.wakeup_gpio, 1);
	msleep(100);
	bl_ts_set_wakeup(1);
	msleep(100);
	bl_ts_wakeup();
	msleep(50);
	return 0;
}



void bl_ts_set_wakeup(unsigned char level)
{
	unsigned int wakeup_gpio;
	DEBUG();
	
	//#if(TS_CHIP == BL8XXX_60)
	wakeup_gpio = bl_ts->config_info.wakeup_gpio;
	//#else
	//wakeup_gpio = bl_ts->config_info.irq_gpio;
	//#endif

	gpio_direction_output(wakeup_gpio, level);
	
}

static void bl_ts_wakeup(void)
{
	bl_ts_set_wakeup(1);
	mdelay(50);
	bl_ts_set_wakeup(0);
	mdelay(50);
	bl_ts_set_wakeup(1);
}

void bl_ts_set_reset(unsigned char level)
{
	unsigned int wakeup_gpio;
	DEBUG();


	wakeup_gpio = bl_ts->config_info.wakeup_gpio;
	//wakeup_gpio = bl_ts->config_info.irq_gpio;
	gpio_direction_output(wakeup_gpio, level);
	
}
#if 0
static void bl_ts_reset(void)
{
	bl_ts_set_reset(1);
	mdelay(50);
	bl_ts_set_reset(0);
	mdelay(50);
	bl_ts_set_reset(1);
}
#endif
static void bl_ts_free_gpio(struct ts_info *ts)
{
	free_irq(ts->config_info.irq_number, &ts->dev_id); 
	gpio_free(ts->config_info.irq_gpio);  

	//#if(TS_CHIP == BL8XXX_60)
	gpio_free(ts->config_info.wakeup_gpio);
	//#endif
}
#if 0
extern int pinmap_set(u32 offset, u32 value);
extern u32 pinmap_get(u32 offset);
static void bl_pin_ctl_set(int powerup)
{
	u32 value = 0;

	value = pinmap_get(REG_PIN_EXTINT1);
	//printk("btl pinmap=0x%x",value);
	if (!powerup) {
		value |= BIT_PIN_WPD;
		value &= ~BIT_PIN_WPU;
	} else {
		value |= BIT_PIN_WPU;
		value &= ~BIT_PIN_WPD;
        }
	//printk("btl pinmap=0x%x",value);
        pinmap_set(REG_PIN_EXTINT1, value);
}
#endif
void bl_ts_set_irq(void)
{
	gpio_direction_input(bl_ts->config_info.irq_gpio);
}

/******Betterlife TS dirver Optional features/functions******/

/********ac/usb power detect functions*********/
/*
static int bl_strcmp(unsigned char *str1,unsigned char *str2,unsigned char len)
{
	unsigned char i;
	
	for(i=0;i<len;i++){
		if(str1[i] != str2[i]){
			return -1;
		}
	}
	return 0;
}
*/
#ifdef AC_USB_POWER_DETECT_ENABLE
static int bl_strcmp(unsigned char *str1,unsigned char *str2,unsigned char len)
{
	unsigned char i;
	for(i=0;i<len;i++){
		if(str1[i] != str2[i]){
			return -1;
		}
	}
	return 0;
}
#if 0
static void bl_ts_ac_usb_power_detect_work(struct work_struct *work)
{
	struct ts_info *ts = bl_ts;
	struct file *usb_filp = NULL;
	struct file *ac_filp = NULL;
	mm_segment_t old_fs;
	loff_t offset = 0;
	unsigned char usb_buf[2]={0};
	unsigned char ac_buf[2]={0};
	static unsigned usb_file_open_fail = 0;
	static unsigned ac_file_open_fail = 0;
	static unsigned char online_bak = 0;
	unsigned char fw_ac_usb_value = 0xFF;
	int ret = -1;

	DEBUG();
	if(!ts->driver.suspend)
	{
				if(usb_file_open_fail<5){
			printk("bl_ts_ac_usb_power_detect_work 11111\n");
			usb_filp = filp_open(USB_POWER_ONLINE_STATUS_PATH, O_RDONLY, 0);
				}else{
			printk("bl_ts_ac_usb_power_detect_work 2222\n");
				}

				if(ac_file_open_fail<5){
			printk("bl_ts_ac_usb_power_detect_work 333333\n");
			ac_filp = filp_open(AC_POWER_ONLINE_STATUS_PATH, O_RDONLY, 0);
				}else{
			printk("bl_ts_ac_usb_power_detect_work 444444\n");
				}			

		if(IS_ERR(usb_filp)){
					usb_file_open_fail++;
			printk("bl_ts_ac_usb_power_detect_work open file:%s fail!! %d times\n",USB_POWER_ONLINE_STATUS_PATH,usb_file_open_fail);
		}
		else if(IS_ERR(ac_filp)){
					ac_file_open_fail++;
			printk("bl_ts_ac_usb_power_detect_work open file:%s fail!! %d times \n",AC_POWER_ONLINE_STATUS_PATH,ac_file_open_fail);
				}
				
		else{
			printk("bl_ts_ac_usb_power_detect_work 55555\n");
				old_fs = get_fs();
				set_fs(KERNEL_DS);

			usb_filp->f_op->read(usb_filp, (char *)usb_buf, 1, &offset);
			ac_filp->f_op->read(ac_filp, (char *)ac_buf, 1, &offset);
			printk("bl_ts_ac_usb_power_detect_work usb_buf[0]=0x%x ac_usb[0]= 0x%x\n",usb_buf[0],ac_buf[0]);
			if(usb_buf[0] == '1' || ac_buf[0] == '1'){
					ts->driver.ac_usb_power_online = 0x01;		
				}else{
					ts->driver.ac_usb_power_online = 0x00;
				}
			printk("bl_ts_ac_usb_power_detect_work ac_usb_power_online = 0x%x\n",ts->driver.ac_usb_power_online);
			bl_i2c_lock(1);
			ret = bl_read_reg(ts->driver.client, 0x8B, &fw_ac_usb_value);
					
			printk("bl_ts_ac_usb_power_detect_work ret = %d fw_ac_usb_value=0x%x\n",ret,fw_ac_usb_value);
			if((online_bak != ts->driver.ac_usb_power_online) || ((ret == 0) && fw_ac_usb_value != ts->driver.ac_usb_power_online))
			{
					online_bak = ts->driver.ac_usb_power_online;
					bl_send_power_state(ts->driver.ac_usb_power_online);

				printk("bl_ts_ac_usb_power_detect_work bl_send_power_state online_bak=%d\n",online_bak);
				}
			bl_i2c_lock(0);
				set_fs(old_fs);
			filp_close(usb_filp, NULL);  
			filp_close(ac_filp, NULL);  
		}

		schedule_delayed_work(&bl_ts->driver.dwork,msecs_to_jiffies(POLLING_TIME));
	}
}
#else

void Btl_DrvReadFile(char *pFilePath, u8 *pBuf, u16 nLength)
{
    struct file *pFile = NULL;
    mm_segment_t old_fs;
    ssize_t nReadBytes = 0;    

    old_fs = get_fs();
    set_fs(get_ds());

    pFile = filp_open(pFilePath, O_RDONLY, 0);
    if (IS_ERR(pFile)) {
        printk("bl_ts_ac_usb_power_detect_work Open file failed: %s\n", pFilePath);
        return;
    }

    pFile->f_op->llseek(pFile, 0, SEEK_SET);
    nReadBytes = pFile->f_op->read(pFile, pBuf, nLength, &pFile->f_pos);

    set_fs(old_fs);        
    filp_close(pFile, NULL);    
}

static void bl_ts_ac_usb_power_detect_work(struct work_struct *work)
{
	struct ts_info *ts = bl_ts;
	//struct file *filp = NULL;
	//mm_segment_t old_fs;
	//loff_t offset = 0;
	int ret = -1;
	unsigned char fw_ac_usb_value = 0xFF;
	unsigned char buf[20]={0};
	//static unsigned file_open_fail = 0;
	static unsigned char charging_bak = 0;
	static char *status_text[] = {"Unknown", "Charging", "Discharging", "Not charging", "Full"};//power_supply_sysfs.c
	DEBUG();
	if(!ts->driver.suspend)
	{

		Btl_DrvReadFile(BATTERY_CHARGE_STATUS_PATH,buf,8);
	
		if(!bl_strcmp(buf,status_text[1],8)){
			ts->driver.charging = 0x01;		
		}else{
			ts->driver.charging = 0x00;
		}
 
		bl_i2c_lock(1);
		ret = bl_read_reg(ts->driver.client, 0x8B, &fw_ac_usb_value);
				
		if((!ret) && ((charging_bak != ts->driver.charging) || (fw_ac_usb_value != ts->driver.charging)))
		{
			charging_bak = ts->driver.charging;
			//bl_send_power_state(ts->driver.charging);
			ret = bl_write_reg(ts->driver.client, 0x8B, ts->driver.charging);
			if(!ret)
			{
				printk("bl_ts_ac_usb_power_detect_work bl_write_reg ok\n");
			}else{
				printk("bl_ts_ac_usb_power_detect_work bl_write_reg error\n");
			}
		}
		bl_i2c_lock(0);	
	}

	schedule_delayed_work(&bl_ts->driver.dwork,msecs_to_jiffies(POLLING_TIME));

}
#endif

static void bl_ts_ac_usb_power_detect_init(struct delayed_work *dwork)
{
	DEBUG();
	INIT_DELAYED_WORK(dwork,bl_ts_ac_usb_power_detect_work);
	schedule_delayed_work(dwork,msecs_to_jiffies(POLLING_TIME));
}
#endif

/************vkeys functions**************/
#ifdef	HAVE_TOUCH_KEY	
static void bl_vkeys_init(void)
{
	struct ts_info *ts = bl_ts;
	unsigned char i;

	DEBUG();

	ts->vkeys.num = KEY_NUM;
	ts->vkeys.press = 0x00;
	ts->vkeys.release = 0x00;
	for(i=0;i<KEY_NUM;i++){

		ts->vkeys.value[i].code = vkeys_code[i];
		ts->vkeys.value[i].x0 = vkeys_dim[i][0];
		ts->vkeys.value[i].y0 = vkeys_dim[i][1];
		ts->vkeys.value[i].x1 = vkeys_dim[i][2];
		ts->vkeys.value[i].y1 = vkeys_dim[i][3];
		__set_bit(ts->vkeys.value[i].code, ts->driver.input_dev->keybit);
	}	
}
#endif

/***********proximity functions**********/



/*********gesture wakeup functions**********/
#ifdef	GESTURE_RESUME_ENABLE
static void bl_ts_gesture_resume(unsigned char gesture)
{
	struct ts_info *ts = bl_ts;
	
	DEBUG();

	if(gesture){//one time
		
		msleep(500);
		if(!ts->driver.gesture_resume){
			input_report_key(ts->driver.input_dev, GESTURE_RESUME_KEY, 1);
			input_sync(ts->driver.input_dev);
			input_report_key(ts->driver.input_dev, GESTURE_RESUME_KEY, 0);
			input_sync(ts->driver.input_dev);
			msleep(500);
			if(!ts->driver.suspend){
				ts->driver.gesture_resume = 1;
			}
		}
	}
}
#endif

/******Betterlife TS dirver Optional features/functions end******/

static int bl_ts_read_xy_data(struct ts_info *ts)
{
	struct i2c_msg msgs[2];
	unsigned char *data; 

	int ret;
	
	//DEBUG();

	#ifdef BTL_CTP_PROXIMITY_SENSOR
	if(call_flag == 1)
	{
		bl_read_reg(bl_ts->driver.client, BTL_CTP_PROXIMITY_FLAG_REG, &ts->ps_value);
		if (ts->ps_value  == BTL_CTP_PROXIMITY_NEAR)//0xC0 near
			return 0;
	}
	#endif

	//struct ts_xy_data	xy_data;
	data = (unsigned char *)(&ts->xy_data);
	//#if(TS_CHIP != BL6XXX)
	//data[0] = 0x00; // bl6xx0 start reg offset // 0x00 // bl8xxx start reg offset
	//#else	
	data[0] = 0x01; // bl6xx0 start reg offset // 0x00 // bl8xxx start reg offset
	//#endif

	msgs[0].addr = ts->driver.client->addr;
	msgs[0].flags = 0x00;  		// 0x00: write 0x01:read
	msgs[0].len = 1;
	msgs[0].buf = data;
	//msgs[0].scl_rate = TS_I2C_SPEED;//only for rockchip platform

	msgs[1].addr = ts->driver.client->addr;
	msgs[1].flags = 0x01;  		// 0x00: write 0x01:read 
	msgs[1].len = sizeof(ts->xy_data);
	msgs[1].buf = data;
	//msgs[1].scl_rate = TS_I2C_SPEED;//only for rockchip platform

	ret = i2c_transfer( ts->driver.client->adapter, msgs, 2);
	if(ret < 0){
		//BL_PRINTF("___%s:i2c read xy_data err___\n",__func__);
		return -1;
	}

	return 0;

}

static void bl_ts_report_xy(struct ts_info *ts)
{

	int id;
	//int sync;
	int x, y;
	//int i;
	//int ret;
	//int is_key_down =0;
	//unsigned int press;
	//static unsigned int release = 0;
	struct input_dev *input_dev;



	struct ts_xy_data *xy_data;

	#ifdef	HAVE_TOUCH_KEY
	int key_id;
	#endif

	//DEBUG();
	xy_data = &ts->xy_data;
	input_dev = ts->driver.input_dev;
	
	#ifdef BL_ESD_PROTECT
	//lgj add for esd point_num <=2
	if(xy_data->point_num > MAX_POINT_NUM)
	{
		return;
	}

	
	if(xy_data->gesture == 0x99)
	{
		//gesture_num ++ ;
		//BTL_DEBUG("lgj bl_ts_report_xy xy_data->gesture == 0x99\n");
		return;
	}

	if(xy_data->point_num == 1 || xy_data->point_num == 2)
	{
		esd_mode_kernel_flag = 0;
	
		#if 0	
		ret = bl_write_reg(bl_ts->driver.client, BL_ESD_PROTECT_ADDR, 1);//esd_mode_kernel_flag);
			
		if(ret < 0)
		{	
			//BTL_DEBUG("bl_esd_check_func esd_check_mode BL_ESD_PROTECT_START_ADDR i2c error\n");
			//return -1;
		}
		#endif
	}
	#endif
	

	#ifdef BTL_CTP_PROXIMITY_SENSOR
	ps_input_dev = ts->driver.ps_input_dev;
	if(call_flag == 1)
	{
		//BTL_DEBUG("ts->ps_value=0x%x \n", ts->ps_value);
		if (ts->ps_value  == BTL_CTP_PROXIMITY_NEAR)//near  0xC0
		{
			if(PROXIMITY_STATE==1)
			{
				//BTL_DEBUG("%s() Line:%d Tp already to near\n", __FUNCTION__, __LINE__);
			}
			else
			{
				PROXIMITY_STATE = 1;
				input_report_abs(ps_input_dev, ABS_DISTANCE, !PROXIMITY_STATE);
				input_sync(ps_input_dev);
			}
			return ;
		}
		else if(ts->ps_value == BTL_CTP_PROXIMITY_LEAVE)//farKEY_MENU  0xE0
		{
			if(PROXIMITY_STATE==0)
			{
				//BTL_DEBUG("%s() Line:%d Tp already to far\n", __FUNCTION__, __LINE__);
			}
			else
			{
				PROXIMITY_STATE = 0;
				input_report_abs(ps_input_dev, ABS_DISTANCE, !PROXIMITY_STATE);
				input_sync(ps_input_dev);
			}
		}
	}
	#endif

	/* report points */
	//for ( id = 0; id <xy_data->point_num; id++){
	for ( id = 0; id < MAX_POINT_NUM; id++)
	{

		if((xy_data->point[id].event == CONTACT) || (xy_data->point[id].event == DOWN)) 
		{
			if(xy_data->point_num > 0 && xy_data->point_num <= MAX_POINT_NUM)
			{
			x = (xy_data->point[id].xh<<8)|(xy_data->point[id].xl);
		 	y = (xy_data->point[id].yh<<8)|(xy_data->point[id].yl);
		
			#if MULTI_PROTOCOL_TYPE_B
			input_mt_slot(input_dev, xy_data->point[id].id);
			input_mt_report_slot_state(input_dev, MT_TOOL_FINGER, true);
			#endif

			input_report_abs(input_dev, ABS_MT_POSITION_X, x);
			input_report_abs(input_dev, ABS_MT_POSITION_Y, y);
			input_report_key(input_dev, BTN_TOUCH, 1);

			#if !MULTI_PROTOCOL_TYPE_B
			input_mt_sync(input_dev);
			#endif
			//BTL_DEBUG("===x%d = %d,y%d = %d ====",id, x, id, y);
			}

		//lgj add for mult points
		}else 
		if(xy_data->point[id].event == UP)
		{
			if(xy_data->point_num >= 0 && xy_data->point_num <= MAX_POINT_NUM)
			{
				input_report_key(input_dev, BTN_TOUCH, 0);
				
				#if !MULTI_PROTOCOL_TYPE_B
				input_mt_sync(input_dev);
				#endif
			}
		//lgj add for mult points
		}
		else
		{
			#if MULTI_PROTOCOL_TYPE_B
			input_mt_slot(input_dev, xy_data->point[id].id);
			input_mt_report_slot_state(input_dev, MT_TOOL_FINGER, false);
			#endif
		}
		
	}

		//BTL_DEBUG("lgj xy_data->gesture == 0x99 ===x%d = %d,y%d = %d ====",id, x, id, y);
		//return ;

	#if 0 //lgj add 
	if(0 == xy_data->point_num) 
	{
		for(i = 0; i < MAX_POINT_NUM; i ++) 
		{
			#if MULTI_PROTOCOL_TYPE_B
			input_mt_slot(input_dev, i);
			input_mt_report_slot_state(input_dev, MT_TOOL_FINGER, false);
			#endif
		}
		input_report_key(input_dev, BTN_TOUCH, 0);
	
		#if !MULTI_PROTOCOL_TYPE_B
		input_mt_sync(input_dev);
		#endif

	}
	#endif //lgj add for mult points
	
	input_sync(input_dev);
}

static irqreturn_t bl_ts_irq(int irq, void *dev)
{
	struct ts_info *ts;		
	//int ret = -1;
	ts =bl_ts;
	//DEBUG();
			
	if(ts->config_info.ctp_used)
	{
	disable_irq_nosync(ts->config_info.irq_number);// Disable ts interrupt
	thread_syn_flag=1; 
	wake_up_interruptible(&waiter);
	}
	//bl_i2c_lock(1);
	//ret = bl_ts_read_xy_data(ts);
	//if(!ret)
	//{//i2c maybe suspend too
	//	bl_ts_report_xy(ts);
	//}
	//bl_i2c_lock(0);
	//#ifdef BL_ESD_PROTECT
	//esd_int_flag = 0;
	//#endif 
	return IRQ_HANDLED;
}


//int bl_ts_suspend(struct i2c_client *client, pm_message_t mesg)
static int bl_ts_suspend(struct device *dev)
{
	struct ts_info *ts;	

	ts =bl_ts;
	//printk("sky bl_ts_suspend call_flag=%d",call_flag);
	DEBUG();

	#ifdef BTL_CTP_PROXIMITY_SENSOR
        printk("sky bl_ts_suspend bl_ps_flag=%d",atomic_read(&bl_ps_flag));
	if(atomic_read(&bl_ps_flag) == 0)
	{
		g_suspend_mode = MODE_SUSPEND_NORMAL;
	}
	else 
	{
		g_suspend_mode = MODE_SUSPEND_PROXY;
             input_report_key(ts->driver.input_dev, BTN_TOUCH, 0);
            #if !MULTI_PROTOCOL_TYPE_B
            input_mt_sync(ts->driver.input_dev);
            #endif
	      input_sync(ts->driver.input_dev);       
		return 0;	
	}
	#endif

	#ifdef BL_ESD_PROTECT
	reg_value_F9_pre = 0xFFFF;
	esd_mode_kernel_flag = 0;
	run_num = 0;

	#if 0
	bl_i2c_lock(1);
	ret = bl_write_reg(bl_ts->driver.client, BL_ESD_PROTECT_ADDR, 0);//esd_mode_kernel_flag);
	bl_i2c_lock(0);

	if(ret < 0)
	{	
		BTL_DEBUG("bl_esd_check_func esd_check_mode BL_ESD_PROTECT_START_ADDR i2c error\n");
		//return -1;
	}
	#endif	

	bl_esd_switch(ts->driver.client, SWITCH_OFF);
	#endif

	//printk("___debug_info=0x%x,chipid=%d,pjid=%d___\n",debug_info,ts->chip_info.chip_id,ts->chip_info.pj_id);
	if(ts->config_info.ctp_used)
	{			
		
		#ifdef BL_CTP_GESTURE_ENABLE
		#ifdef	GESTURE_RESUME_ENABLE
		if (device_may_wakeup(&ts->driver.client->dev))
		{
			enable_irq_wake(ts->driver.client->irq);
			bl_i2c_lock(1);
			bl_chip_switch_mode(GESTURE_MODE);
			bl_i2c_lock(0);
			ts->driver.gesture_resume = 0;
		}
			#endif
		#else
		//disable_irq_nosync(ts->config_info.irq_number);	
		disable_irq(bl_ts->config_info.irq_number);
		bl_i2c_lock(1);
		bl_chip_switch_mode(SLEEP_MODE);	
		bl_i2c_lock(0);
		#endif
            input_report_key(ts->driver.input_dev, BTN_TOUCH, 0);
        #if !MULTI_PROTOCOL_TYPE_B
            input_mt_sync(ts->driver.input_dev);
        #endif
	      input_sync(ts->driver.input_dev);       

		#ifdef AC_USB_POWER_DETECT_ENABLE
		cancel_delayed_work_sync(&ts->driver.dwork);
		#endif	

	}
	ts->bl_is_suspend = 1;
	return 0;
}

int TP_face_mode_switch_incall(void);
//int bl_ts_resume(struct i2c_client *client)
static int bl_ts_resume(struct device *dev)
{
	struct ts_info *ts;
	unsigned char i;

#ifdef BL_CTP_GESTURE_ENABLE	
	unsigned char value = 0;
#endif
	ts =bl_ts;
	//printk("sky bl_ts_resume call_flag=%d",call_flag);
	DEBUG();

	#ifdef BTL_CTP_PROXIMITY_SENSOR
        printk("sky bl_ts_resume bl_ps_flag=%d g_suspend_mode=%d",atomic_read(&bl_ps_flag),g_suspend_mode);
	if(g_suspend_mode == MODE_SUSPEND_PROXY)
	{
		g_suspend_mode = 0;
		return 0;	
	}
	#endif
	
	if(ts->config_info.ctp_used)
	{
		ts->driver.suspend = 0;
		#ifdef BL_CTP_GESTURE_ENABLE
		//lgj add for Gesture resume
		bl_i2c_lock(1);
		bl_read_reg(ts->driver.client, 0xA5, &value);
		bl_i2c_lock(0);
		#ifdef	GESTURE_RESUME_ENABLE
		if (device_may_wakeup(&ts->driver.client->dev))
		{
			disable_irq_wake(ts->driver.client->irq);
			bl_i2c_lock(1);
			bl_chip_switch_mode(ACTIVE_MODE);
			bl_i2c_lock(0);
			ts->driver.gesture_resume = 1;
		}		
		#endif
		#else
		bl_ts_wakeup();
	
		#ifdef	BL_CTP_CHECK_IC_READY
		bl_check_ic_ready();
		#endif

		enable_irq(ts->config_info.irq_number);
		#endif

		#ifdef	HAVE_TOUCH_KEY
		for(i=0;i<KEY_NUM;i++){
			input_report_key(ts->driver.input_dev,ts->vkeys.value[i].code, 0);
		}
		#endif

		for(i=0;i<ts->config_info.max_point_number;i++)
		{
			input_mt_slot(ts->driver.input_dev,i);
			input_report_abs(ts->driver.input_dev, ABS_MT_TRACKING_ID, -1);
		}
		input_sync(ts->driver.input_dev);
	#ifdef BTL_CTP_PROXIMITY_SENSOR
		if(g_suspend_mode == MODE_SUSPEND_NORMAL)
		{
			if(g_proxy_need_resend == 1)
				TP_face_mode_switch(1);
			else if(g_proxy_need_resend == 2)
				TP_face_mode_switch(0);
			g_proxy_need_resend = 0;
		}
	#endif
		#ifdef AC_USB_POWER_DETECT_ENABLE
		schedule_delayed_work(&ts->driver.dwork,msecs_to_jiffies(POLLING_TIME));
		#endif

		#if(TS_CHIP != BL8XXX_60)
		bl_ts_set_irq();
		#endif

		ts->bl_is_suspend = 0;

		#ifdef BL_ESD_PROTECT
		bl_esd_switch(ts->driver.client, SWITCH_ON);
		#endif
	}
	g_suspend_mode = 0;
	return 0;
}

#ifdef BTL_CTP_PROXIMITY_SENSOR
#if 0
/***********************************************************************************************/
static void bl_pls_report_init(void)
{
	BL_PS_DBG("%s\n",__func__);
    if (NULL != ps_input_dev)
    {
    	input_report_abs(ps_input_dev, ABS_DISTANCE, 1); //report far
    	input_sync(ps_input_dev);
}
}
#endif
static int TP_face_mode_switch(int on)///enable  ctp sensor
{
	u8 data[2];
	u8 i=0;
	u8 read_value;
	int ret = -1;
		
	BL_PS_DBG("TP_face_mode_switch on=%d",on);

 	data[0] = BTL_CTP_PROXIMITY_MODE_REG;
	//data[1] = 0x00;
	
	if (1 == on)
	{
		data[1] = 0x01;

	bl_i2c_lock(1);

		for(i=0;i<3;i++)
	{
		       mdelay(2);
               ret = bl_i2c_txdata(bl_ts->driver.client, data, 2);
			//ret = i2c_master_send(bl_ts->driver.client, &data[0], 2);
				ret = bl_read_reg(bl_ts->driver.client, BTL_CTP_PROXIMITY_MODE_REG, &read_value);
				if(read_value == data[1])
					break;
	}

		if(i == 3)
	{
		    printk("TP_face_mode_switch on write error\n");
	       call_flag_retry = 1;
		}else{
            printk("TP_face_mode_switch on write ok\n");
            call_flag_retry = 0;
        }
		call_flag = 1;
		bl_i2c_lock(0);
	}
	else
	{
            //off
             data[1] = 0x00;

		bl_i2c_lock(1);
	for(i=0;i<3;i++)
	{
		       mdelay(2);
               ret = bl_i2c_txdata(bl_ts->driver.client, data, 2);
		ret = bl_read_reg(bl_ts->driver.client, BTL_CTP_PROXIMITY_MODE_REG, &read_value);

		if(read_value == data[1])
			break;
		}
		if(i == 3)
		{
		       printk("TP_face_mode_switch on write error\n");
		}else{
               printk("TP_face_mode_switch on write ok\n");
	}
		call_flag = 0;
	bl_i2c_lock(0);

	}

	return ret;
}

int TP_face_mode_switch_incall(void)
{
    u8 i=0;
     int ret = -1;
   // bl_i2c_lock(1);   
       for(i=0;i<3;i++)
	{
		mdelay(2);
		ret = bl_write_reg(bl_ts->driver.client,BTL_CTP_PROXIMITY_MODE_REG, 0x01);

		if(0 == ret)
		{
		        printk("TP_face_mode_switch_incall backup ok \n");
			break;
          }else{
            printk("TP_face_mode_switch_incall backup error\n");
		}
	}
    //bl_i2c_lock(0);
    
    return ret;
}

static int bl_ps_open(struct inode *inode, struct file *file)
{
	BL_PS_DBG("%s\n", __func__);
	if (bl_ps_opened)
		return -EBUSY;
	bl_ps_opened = 1;
	return 0;
}

static int bl_ps_release(struct inode *inode, struct file *file)
{
	BL_PS_DBG("%s", __func__);
	bl_ps_opened = 0;
	//TP_face_mode_switch(0);
	return 0;
}

static long bl_ps_ioctl(struct file *file, unsigned int cmd,unsigned long arg)
{
	void __user *argp = (void __user *)arg;
	int flag;
	int plag;
	char strbuf[256];
	//BTL_DEBUG(KERN_EMERG "%s: cmd %d", __func__, _IOC_NR(cmd));

	//handle ioctl
	switch (cmd) {

	case LTR_IOCTL_GET_PFLAG:
	//case LTR_IOCTL_GET_LFLAG:
		//flag = atomic_read(&p_flag);
		flag = atomic_read(&bl_ps_flag);
		plag=PROXIMITY_STATE;
		if (copy_to_user(argp, &flag, sizeof(flag))) 
		{
			return -EFAULT;
		}
		break;

	case LTR_IOCTL_GET_DATA:
		break;

	case LTR_IOCTL_GET_CHIPINFO:
        printk("hjdpls, BL Proximity Sensor IOCTL get chip information \n");
		sprintf(strbuf, "LTR558ALS");
		if(copy_to_user(argp, strbuf, strlen(strbuf)+1))
			return -EFAULT;
		break;

	case LTR_IOCTL_SET_PFLAG:
	//case LTR_IOCTL_SET_LFLAG:
		if (copy_from_user(&flag, argp, sizeof(flag))) {
			return -EFAULT;
		}
		BL_PS_DBG("LTR_IOCTL_SET_PFLAG=%d,g_suspend_mode=%d\n",flag,g_suspend_mode);
             atomic_set(&bl_ps_flag, flag);
		if(flag==1){
			if(g_suspend_mode == MODE_SUSPEND_NORMAL)
				g_proxy_need_resend = 1;
			else
			TP_face_mode_switch(1);
		}
		else if(flag==0) {
			if(g_suspend_mode == MODE_SUSPEND_NORMAL)
				g_proxy_need_resend = 2;
			else
			TP_face_mode_switch(0);
		}
		break;
		
	default:
		pr_err("%s: invalid cmd %d\n", __func__, _IOC_NR(cmd));
		return -EINVAL;
	}

	return 0;
	
}

static struct file_operations bl_ps_fops = {
	.owner		= THIS_MODULE,
	.open		= bl_ps_open,
	.release	= bl_ps_release,
	.unlocked_ioctl	= bl_ps_ioctl,
};

static struct miscdevice bl_ps_device = {
	.minor= MISC_DYNAMIC_MINOR,
	.name = BL_PS_DEVICE,
	.fops = &bl_ps_fops,
};

/***********************************************************************************************/
#endif

#ifdef CONFIG_HAS_EARLYSUSPEND
static void bl_ts_early_suspend(struct early_suspend *handler)
{

	DEBUG();

	bl_ts_suspend(bl_ts->driver.client, PMSG_SUSPEND);
}

static void bl_ts_early_resume(struct early_suspend *handler)
{

	DEBUG();

	bl_ts_resume(bl_ts->driver.client);
}
#endif 


int bl_ts_remove(struct i2c_client *client)
{
	struct ts_info *ts;	
	ts =bl_ts;

	DEBUG();

	if((ts->config_info.ctp_used)&&(ts != NULL))
	{

		#ifdef AC_USB_POWER_DETECT_ENABLE
		cancel_delayed_work_sync(&ts->driver.dwork);
		#endif
		
		//bl_ts_free_gpio(ts);
		
		#ifdef CONFIG_HAS_EARLYSUSPEND
		unregister_early_suspend(&ts->driver.early_suspend);
		#endif
	
		if(ts->driver.input_dev != NULL)
		{
			input_unregister_device(ts->driver.input_dev);
			input_free_device(ts->driver.input_dev);
		}

		if ( ts->driver.proc_entry != NULL ){
			remove_proc_entry(DRIVER_NAME, NULL);
		}
	
		if(ts->driver.ts_thread != NULL)
		{
			BL_PRINTF("___kthread stop start___\n");
			thread_syn_flag=1;
			wake_up_interruptible(&waiter);
			kthread_stop(ts->driver.ts_thread);
			ts->driver.ts_thread = NULL;
			BL_PRINTF("___kthread stop end___\n");
		}
		
		if(bl_ts->driver.client != NULL){
			i2c_unregister_device(bl_ts->driver.client);			
		}

		//btl_power_off(ts);
		//btl_power_deinit(ts);
		//kfree(bl_ts);
	}

	#ifdef BL_ESD_PROTECT
	destroy_workqueue(bl_esd_check_workqueue);
	#endif

        #if defined(CONFIG_ADF)
	adf_unregister_client(&bl_ts->fb_notif);
	#endif

	return 0;
}

static int bl_ts_init_input_dev(struct ts_info *ts)
{
	struct input_dev *input_dev;


	struct device *dev;	
	int err;

	DEBUG();

	dev = &ts->driver.client->dev;

	/* allocate input device */
	#ifdef BTL_CTP_PROXIMITY_SENSOR
	ts->driver.ps_input_dev = ps_input_dev = input_allocate_device();
	ps_input_dev->name = BL_PS_INPUT_DEV;
	set_bit(EV_ABS, ps_input_dev->evbit);
	input_set_abs_params(ps_input_dev, ABS_DISTANCE, 0, 1, 0, 0);

	err = input_register_device(ps_input_dev);
	if (err) {
		dev_err(dev,"bl_ts_probe: failed to register input device: %s\n",dev_name(dev));
		//goto exit_input_register_device_failed;
	}

	err = misc_register(&bl_ps_device);
	if (err) {
		BTL_DEBUG("%s: bl_ps_device register failed\n", __func__);
		//goto exit_input_register_device_failed;
	}
	#endif

	ts->driver.input_dev = input_allocate_device();
	if ( ts->driver.input_dev == NULL ) {
		dev_err(dev, "Unable to allocate input device for device %s.\n", DRIVER_NAME);
		return -1;
	}

	#ifdef TOUCH_VIRTUAL_KEYS
	bl_ts_virtual_keys_init();
	#endif
		
	input_dev = ts->driver.input_dev;
	input_dev->dev.parent = dev;
	input_dev->name = DRIVER_NAME;
	input_dev->id.bustype = BUS_I2C;
	input_dev->id.version = 0x0001; 	

	/* config input device */
	#ifdef	HAVE_TOUCH_KEY
	bl_vkeys_init();
	#endif

	__set_bit(ABS_MT_TOUCH_MAJOR, input_dev->absbit);
	__set_bit(ABS_MT_POSITION_X, input_dev->absbit);
	__set_bit(ABS_MT_POSITION_Y, input_dev->absbit);
	__set_bit(ABS_MT_WIDTH_MAJOR, input_dev->absbit);
	__set_bit(KEY_MENU,  input_dev->keybit);
	__set_bit(KEY_BACK,  input_dev->keybit);
	__set_bit(KEY_APPSELECT,  input_dev->keybit);
	__set_bit(BTN_TOUCH, input_dev->keybit);
	__set_bit(INPUT_PROP_DIRECT, input_dev->propbit);
       
	#if MULTI_PROTOCOL_TYPE_B
	input_mt_init_slots(input_dev, ts->config_info.max_point_number,0);
	#endif
    
	input_set_abs_params(input_dev, ABS_MT_POSITION_X, 0, ts->config_info.max_x_res, 0, 0);
	input_set_abs_params(input_dev, ABS_MT_POSITION_Y, 0, ts->config_info.max_y_res, 0, 0);
	input_set_abs_params(input_dev, ABS_MT_TOUCH_MAJOR, 0, 255, 0, 0);
	input_set_abs_params(input_dev, ABS_MT_WIDTH_MAJOR, 0, 255, 0, 0);
       __set_bit(EV_SYN, input_dev->evbit);
       __set_bit(EV_ABS, input_dev->evbit);
      //__set_bit(EV_KEY, input_dev->evbit);


	/* register input device */
	err = input_register_device(input_dev);
	if ( err ) {
		input_free_device(ts->driver.input_dev);
		ts->driver.input_dev = NULL;
		dev_err(dev, "Unable to register input device for device %s.\n", DRIVER_NAME);
		return -1;
	}
	
	return 0;
}


#if 0//def BL_ESD_PROTECT
void bl_key_timer_function(unsigned long data)
{
	atomic_set(&report_timeout,1);
}
#endif

#if defined(CONFIG_ADF)
/*

 * touchscreen's suspend and resume state should rely on screen state,

 * as fb_notifier and early_suspend are all disabled on our platform,

 * we can only use adf_event now

 */
static int adf_notifier_callback(struct notifier_block *noti, unsigned long event,void *data)
{
       struct adf_notifier_event *ev_data = data;
	int adf_event_data;

	if (ev_data && ev_data->data && event == ADF_EVENT_BLANK) {
		adf_event_data = *(int *)ev_data->data;

	   if (adf_event_data == DRM_MODE_DPMS_ON){

		bl_ts_resume(&bl_ts->driver.client->dev);
	   }

	  else if(adf_event_data == DRM_MODE_DPMS_OFF){

		bl_ts_suspend(&bl_ts->driver.client->dev);
	}
  }
	return 0;
}


#endif
//extern int factorymode;
static int bl_ts_handler(void *data)
{
	int ret;
	struct device *dev;
	struct ts_info *ts;
	
	//struct sched_param param = { .sched_priority = TS_THREAD_PRIO};
	
	DEBUG();
	//sched_setscheduler(current, SCHED_RR, &param);

	ts = (struct ts_info *)data;
	dev = &ts->driver.client->dev;
    #if 0
	/* Request platform resources (gpio/interrupt pins) */
	ret = bl_ts_config(ts);
	if(ret){
		dev_err(dev, "bl touch screen config Failed.\n");
		goto ERR_TS_CONFIG;
	}
   #endif
	//bl_pin_ctl_set(1);
	ret = bl_init_chip(ts);

	#ifdef BL_CTP_CHECK_IC_READY
	bl_check_ic_ready();
	#endif
	
	#ifdef BL_AUTO_UPDATE_FARMWARE
       //if(factorymode != 11 ){ 
        	ret = bl_update_fw(ts);
        	//if(ret<0 || (BL_CHIP_ID != ts->chip_info.chip_id)){
        	if(ret<0){
        		dev_err(dev, "bl ts chip init failed.\n");
        		//goto ERR_CHIP_INIT;
        	}else{
        		printk("btl bl_update_fw OK....\n");
               }
       //}
	#endif

	/*init input dev*/
	ret = bl_ts_init_input_dev(ts);
	if(ret){
		dev_err(dev, "init input dev failed.\n");
		goto ERR_INIT_INPUT;
	}

	/* Create Proc Entry File */
	init_waitqueue_head(&ts->debug_queue);
	ts->debug_sync_flag = 0;
	ts->is_apk_debug = 0;
	ts->driver.proc_entry = proc_create(DRIVER_NAME, 0666, NULL,&bl_apk_fops);
	//create_proc_entry(DRIVER_NAME, 0666/*S_IFREG | S_IRUGO | S_IWUSR*/, NULL);
    #if defined(CONFIG_ADF)
        bl_ts->fb_notif.notifier_call = adf_notifier_callback;
        bl_ts->fb_notif.priority = 1000;
        //register_pm_notifier(&bl_ts->fb_notif);
	adf_register_client(&bl_ts->fb_notif);
        BTL_DEBUG("zhangxian adf_notifier_callback\n");
        if (ret) {
            BTL_DEBUG("[FB]Unable to register fb_notifier: %d", ret);
        }
    #elif defined(CONFIG_HAS_EARLYSUSPEND)
    	ts->driver.early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1;
	ts->driver.early_suspend.suspend = bl_ts_early_suspend;
	ts->driver.early_suspend.resume = bl_ts_early_resume;
       register_early_suspend(&ts->driver.early_suspend);
    #endif	
	/* Init irq */
	bl_ts_set_irq();
	ts->dev_id = 0x01;
	//#ifdef USE_THREADED_IRQ
	//ret = request_threaded_irq(ts->config_info.irq_number, NULL, bl_ts_irq,IRQF_TRIGGER_FALLING | IRQF_ONESHOT, DRIVER_NAME, ts);
	//#else
	ret = request_irq(ts->config_info.irq_number, bl_ts_irq,IRQF_TRIGGER_FALLING | IRQF_ONESHOT, DRIVER_NAME, ts);
	//#endif

	//ret = request_threaded_irq(ts->config_info.irq_number, NULL, bl_ts_irq, IRQF_TRIGGER_FALLING|IRQF_ONESHOT, DRIVER_NAME, ts);
	//ret = request_irq(ts->config_info.irq_number, bl_ts_irq, IRQF_TRIGGER_FALLING, DRIVER_NAME, ts);
	//ret = request_irq(ts->config_info.irq_number, bl_ts_irq, IRQF_SHARED|IRQF_TRIGGER_FALLING, DRIVER_NAME, &ts->dev_id);

	if ( ret ) {
		dev_err(dev, "Unable to request irq for device %s.\n", DRIVER_NAME);
		goto ERR_IRQ_REQ;
	}


	ts->driver.client->irq = ts->config_info.irq_number;	
	ts->driver.suspend = 0;
	ts->driver.gesture_resume = 1;
	ts->xy_data.gesture = 0;
	ts->config_info.ctp_used =1;

	#ifdef	BL_CTP_GESTURE_ENABLE
	#ifdef	GESTURE_RESUME_ENABLE
	device_init_wakeup(&ts->driver.client->dev,1);
	#endif

	ret = bl_ts_gesture_init(ts);
    if (ret) {
        BTL_DEBUG("bl init gesture fail");
    }
	#endif
	#ifdef AC_USB_POWER_DETECT_ENABLE
	bl_ts_ac_usb_power_detect_init(&ts->driver.dwork);
	#endif

	#ifdef BL_ESD_PROTECT
	//init_timer(&key_timer);
	//key_timer.expires = jiffies + 10*HZ; 
	//key_timer.data = (unsigned long)ts;     
	//key_timer.function = bl_key_timer_function; 
	//atomic_set(&report_timeout, 0);
	//atomic_set(&ts->is_i2c_busy, 0);
	INIT_DELAYED_WORK(&bl_esd_check_work, bl_esd_check_func);
	bl_esd_check_workqueue = create_workqueue("bl_esd_check");

	// HZ: clock ticks in 1 second generated by system
	ts->clk_tick_cnt = 1 * HZ;
	printk("btl Clock ticks for an esd cycle: %d", ts->clk_tick_cnt);
	spin_lock_init(&ts->esd_lock);
	bl_esd_switch(ts->driver.client, SWITCH_ON);
	#endif

	while (!kthread_should_stop())//while(1)
	{
		set_current_state(TASK_INTERRUPTIBLE);	
		wait_event_interruptible(waiter, thread_syn_flag);
		thread_syn_flag = 0;
		//esd_int_flag = 1;
		set_current_state(TASK_RUNNING);
		//BL_PRINTF("__state = %x_%x_\n",current->state,ts->driver.ts_thread->state);
		//printk("thread_syn_flag = %x_\n",thread_syn_flag);
		//int_num_after++;
		bl_i2c_lock(1);
		ret = bl_ts_read_xy_data(ts);
		//bl_i2c_lock(0);

		if(!ret)
		{//i2c maybe suspend too

			#ifdef BL_ESD_PROTECT
			//mod_timer(&key_timer,jiffies + HZ/5);
			#endif

			#ifdef	BL_CTP_GESTURE_ENABLE
			if(ts->driver.suspend)
			{
			#ifdef	GESTURE_RESUME_ENABLE

			if(ts->driver.suspend){
					//ts->xy_data.gesture = 1;
				bl_ts_gesture_resume(ts->xy_data.gesture);
				}
				#endif
				bl_ts_gesture_report(ts->driver.input_dev, ts->xy_data.gesture);
			}else
			#endif

			{
				bl_ts_report_xy(ts);
			}
		}
		else
		{
			//i2c_read_error_num ++ ;	
			//BL_PRINTF("____read xy_data error___\n");
		}
		bl_i2c_lock(0);
	    //esd_int_flag = 0;
		// Enable ts interrupt
		enable_irq(ts->config_info.irq_number);
	}
	
	BL_PRINTF("Kthread exit,%s(%d)\n",__func__,__LINE__);
	return 0;


ERR_IRQ_REQ:
	#ifdef CONFIG_HAS_EARLYSUSPEND
	unregister_early_suspend(&ts->driver.early_suspend);
	#endif

	//if ( ts->driver.proc_entry ){
		//remove_proc_entry(DRIVER_NAME, NULL); 
		//ts->driver.proc_entry = NULL;
	//}

//ERR_PROC_ENTRY:
	if(ts->driver.input_dev){
		input_unregister_device(ts->driver.input_dev);
		input_free_device(ts->driver.input_dev);
		ts->driver.input_dev = NULL;
	}

ERR_INIT_INPUT:
//ERR_CHIP_INIT:
	//bl_pin_ctl_set(0);	
	bl_ts_free_gpio(ts);

//ERR_TS_CONFIG:
	ts->config_info.ctp_used =0;
	i2c_unregister_device(bl_ts->driver.client);			
	kfree(bl_ts);
	BL_PRINTF("Kthread exit,%s(%d)\n",__func__,__LINE__);
	//do_exit(0);
	return 0;
}


static int greg_rw = 0x00;
static int greg_addr = 0x88;
static int greg_value = 0;
static int greg_len = 0;
static int greg_r_flag=0;
static ssize_t bl_show_reg(struct device *ddri,struct device_attribute *attr,char *buf)
{
	u8 data[100];
	
	//u8 test[30]={0};
	u8 test_buf[20] = {0};
	u8 test_buf16[20] = {0};
	int k;
	
	s16 value16 = 0;
	s16 *pvalue16=NULL;	

	u8 buf1[512] = {0};
	//s16 buf16[2048] = {0};
	u8 buf16[512] = {0};
       data[0] = greg_addr;
	if(greg_rw == 0)//write
	{     bl_i2c_lock(1);
		bl_i2c_rxdata(bl_ts->driver.client, data, 2);
             bl_i2c_lock(0);
		return sprintf(buf,"greg_addr=%x,data[0]=0x%x,data[1]=0x%x\n",greg_addr,data[0],data[1]);
	}
	else if(greg_rw == 1)//read
	{
             bl_i2c_lock(1);
		bl_i2c_rxdata(bl_ts->driver.client, data, greg_len);
             bl_i2c_lock(0);
		if(greg_r_flag == 0)
		{	
			//bl_i2c_rxdata(bl_ts->driver.client, data, greg_len);		
			for(k= 0;k<greg_len;k++)
			{
				memset(test_buf, 0, 20);
				sprintf(test_buf," 0x%x",data[k]);
				strcat(buf1, test_buf);
			}
			return sprintf(buf,"greg_addr = %x data =%s\n",greg_addr,buf1);
		
		}
		else if(greg_r_flag == 1)
          	{		
			for(k = 0; k<greg_len ;)
			{
				pvalue16 = (s16 *)&data[k];
				value16 = *pvalue16;
			
				memset(test_buf16, 0, 20);
				sprintf(test_buf16," %6d",value16);

				k = k + 2;
				strcat(buf16,test_buf16);

			}	
		
			return sprintf(buf,"greg_addr = %x data =%s\n",greg_addr,buf16);
		}
	}
              return sprintf(buf,"error\n");
}

static ssize_t bl_store_reg(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	char *next;
	greg_rw = simple_strtoul(buf, &next, 16);
	greg_addr = simple_strtoul(next+1, &next, 16);
	greg_value = simple_strtoul(next+1, &next, 16);
	greg_r_flag = simple_strtoul(next+1, &next, 16);	

	if(greg_rw == 0)//write
	{
	       bl_i2c_lock(1);
		bl_write_reg(bl_ts->driver.client,greg_addr,greg_value);
             bl_i2c_lock(0);
		//printk("btl write greg_addr=0x%x,greg_value=0x%x\n",greg_addr,greg_value);

	}else if(greg_rw == 1){ //read
		greg_len = greg_value;
		//printk("btl read greg_addr=0x%x",greg_addr);
	}

	return size;
}

static DEVICE_ATTR(reg,0664,bl_show_reg,bl_store_reg);

u32 m_power_stat = 0;
static ssize_t bl_show_powerstate(struct device *ddri,struct device_attribute *attr,char *buf)
{
	return sprintf(buf,"m_power_stat=%d\n",m_power_stat);
}
static ssize_t bl_store_powerstate(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	char *next;
	m_power_stat = simple_strtoul(buf, &next, 16);

	if(m_power_stat == 0)
	{
		//regulator_disable(bl_ts->vdd);
	}
	else
	{
		//regulator_enable(bl_ts->vdd);
	}

	return size;
}

static DEVICE_ATTR(powerstate,0664,bl_show_powerstate,bl_store_powerstate);


//static u32 kernel_version = BL_KERNEL_VERSION;

#if 1//lgj for ps irq enable/disable 
static int status_irq = 0xff;   
static ssize_t bl_show_irqstatus(struct device *ddri,struct device_attribute *attr,char *buf)
{
	return sprintf(buf,"btl irq status = %d\n", status_irq);
}
static ssize_t bl_store_irqstatus(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
 
	char *next;
	status_irq = simple_strtoul(buf, &next, 16);

	if(status_irq == 0)//disable 
      {
            disable_irq(bl_ts->config_info.irq_number);
      }
      else if(status_irq == 1)
      {
            enable_irq(bl_ts->config_info.irq_number);
      }else{
    
      }
    

	return size;
}
static DEVICE_ATTR(irqstatus,0664,bl_show_irqstatus,bl_store_irqstatus);
#endif // end for ps test
static ssize_t bl_show_kernelversion(struct device *ddri,struct device_attribute *attr,char *buf)
{
	return sprintf(buf,"btl kernel version = %s\n",BL_KERNEL_VERSION);
}
static ssize_t bl_store_kernelversion(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	return size;
}
static DEVICE_ATTR(kernelversion,0664,bl_show_kernelversion,bl_store_kernelversion);


static ssize_t bl_show_apkdebug(struct device *ddri,struct device_attribute *attr,char *buf)
{
	return sprintf(buf,"is_apk_debug=%d\n",bl_ts->is_apk_debug);
}
static ssize_t bl_store_apkdebug(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	char *next;
	bl_ts->is_apk_debug = simple_strtoul(buf, &next, 16);

	return size;
}
static DEVICE_ATTR(apkdebug,0664,bl_show_apkdebug,bl_store_apkdebug);


#ifdef TOUCH_VIRTUAL_KEYS
static ssize_t virtual_keys_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	struct ts_info	*pdata = bl_ts;

	#if 0
	return sprintf(buf,"%s:%s:%d:%d:%d:%d:%s:%s:%d:%d:%d:%d:%s:%s:%d:%d:%d:%d\n"
		,__stringify(EV_KEY), __stringify(KEY_BACK),pdata ->virtualkeys[0],pdata ->virtualkeys[1],10,10
		,__stringify(EV_KEY), __stringify(KEY_HOMEPAGE),pdata ->virtualkeys[4],pdata ->virtualkeys[5],10,10
		,__stringify(EV_KEY), __stringify(KEY_MENU),pdata ->virtualkeys[8],pdata ->virtualkeys[9],10,10);
	#else
	return sprintf(buf,"%s:%s:%d:%d:%d:%d:%s:%s:%d:%d:%d:%d:%s:%s:%d:%d:%d:%d\n"
		,__stringify(EV_KEY), __stringify(KEY_BACK),pdata ->virtualkeys[0],pdata ->virtualkeys[1],pdata ->virtualkeys[2],pdata ->virtualkeys[3]
		,__stringify(EV_KEY), __stringify(KEY_HOMEPAGE),pdata ->virtualkeys[4],pdata ->virtualkeys[5],pdata ->virtualkeys[6],pdata ->virtualkeys[7]
		,__stringify(EV_KEY), __stringify(KEY_APPSELECT),pdata ->virtualkeys[8],pdata ->virtualkeys[9],pdata ->virtualkeys[10],pdata ->virtualkeys[11]);
	#endif
}

static struct kobj_attribute virtual_keys_attr = {
	.attr = {
		.name = "virtualkeys.Betterlife_ts",
		.mode = S_IRUGO,
	},
	.show = &virtual_keys_show,
};

static struct attribute *properties_attrs[] = {
	&virtual_keys_attr.attr,
	NULL
};

static struct attribute_group properties_attr_group = {
	.attrs = properties_attrs,
};

static void bl_ts_virtual_keys_init(void)
{
	int ret = 0;
	struct kobject *properties_kobj;

	pr_info("[BTL] %s\n",__func__);

	properties_kobj = kobject_create_and_add("board_properties", NULL);
	if (properties_kobj)
		ret = sysfs_create_group(properties_kobj,&properties_attr_group);

	if (!properties_kobj || ret)
		pr_err("failed to create board_properties\n");
}
#endif


static int gfw_version = 0;
static ssize_t bl_show_fwupdate(struct device *ddri,struct device_attribute *attr,char *buf)
{
	return sprintf(buf,"gfw_version=%d\n",gfw_version);
}
static ssize_t bl_store_fwupdate(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	gfw_version = btl_fw_upgrade_with_app_file(bl_ts->driver.client, "blfirmware.bin");
	printk("gfw_version=0x%x",gfw_version);
	return size;
}
static DEVICE_ATTR(fwupdate,0664,bl_show_fwupdate,bl_store_fwupdate);

//TINNO DEGIN
//WJ ADD FOR FTM FORCE UPDATE
static int force_update_status=0;
static ssize_t bl_show_force_update(struct device *ddri,struct device_attribute *attr,char *buf)
{
    return snprintf(buf, PAGE_SIZE, "%d\n",force_update_status);
}
static ssize_t bl_store_force_update(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
    force_update_status=1;
#ifdef BL_ESD_PROTECT
    bl_esd_switch(bl_ts->driver.client, SWITCH_OFF);
#endif
    if(0==strncmp("host",buf,4)){
        bl_force_update_fw();
    }
#ifdef BL_ESD_PROTECT
    bl_esd_switch(bl_ts->driver.client, SWITCH_ON);
#endif
    force_update_status=0;
    return size;
}
static DEVICE_ATTR(force_update,0664,bl_show_force_update,bl_store_force_update);
//TINNO END

static u16 argument_checksum = 0xFFFF;
static u16 bl_get_fw_argument_checksum(void)
{
	u8  buf[3];
	u8  checksum_ready =0;
	u8  retry = 5;
	u8  ret =0;
	u16 checksum = 0;

	buf[0] = CHECKSUM_CAL_REG;//0x8a
	buf[1] = CHECKSUM_ARG;//0xba
	//bl_send_switch_str();

	mdelay(50);
	bl_i2c_lock(1);
	while(retry--)
	{	
		
		ret = bl_i2c_txdata(bl_ts->driver.client,buf, 2);
		//ret = bl_i2c_write(FW_I2C_ADDR,buf,2);

		if(!ret)
			break;
		mdelay(50);
	}
	if(ret)
	{
		BTL_DEBUG("bl_get_fw_argument_checksum error\n");
		bl_i2c_lock(0);
		return ret;
	}
	
	mdelay(150);

	buf[0] = CHECKSUM_REG;
	ret = bl_i2c_rxdata(bl_ts->driver.client, buf, 3);

	checksum_ready = buf[0];
	retry = 5;
	while((retry--) && (checksum_ready != CHECKSUM_READY))
	{
		mdelay(50);
		buf[0] = CHECKSUM_REG;

		ret = bl_i2c_rxdata(bl_ts->driver.client, buf, 3);

		if(ret)
		{
			bl_i2c_lock(0);
			return ret;
		}
		checksum_ready = buf[0];
	}

	if(checksum_ready != CHECKSUM_READY)
	{
		bl_i2c_lock(0);
		return 1;
	}

	checksum = (buf[1]<<8)+buf[2];
	bl_i2c_lock(0);
	return checksum;
}

static ssize_t bl_show_argument_checksum(struct device *ddri,struct device_attribute *attr,char *buf)
{
	argument_checksum = bl_get_fw_argument_checksum();
	return sprintf(buf,"argument_checksum=0x%x\n",argument_checksum);
}
static ssize_t bl_store_argument_checksum(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	argument_checksum = bl_get_fw_argument_checksum();
	printk("argument_checksum=0x%x",argument_checksum);
	return size;
}
static DEVICE_ATTR(argchecksum,0664,bl_show_argument_checksum,bl_store_argument_checksum);

#ifdef BL_ESD_PROTECT
/*******************************************************
Function:
    switch on & off esd delayed work
Input:
    client:  i2c device
    on:      SWITCH_ON / SWITCH_OFF
Output:
    void
*********************************************************/
void bl_esd_switch(struct i2c_client *client, s32 on)
{
	 struct ts_info *ts;

	ts = i2c_get_clientdata(client);
	spin_lock(&ts->esd_lock);

	if (SWITCH_ON == on) 
	{   // switch on esd
		if (!ts->esd_running) {
			ts->esd_running = 1;
			spin_unlock(&ts->esd_lock);
			BTL_DEBUG("bl_esd_switch started");
			queue_delayed_work(bl_esd_check_workqueue, &bl_esd_check_work, ts->clk_tick_cnt);
		} else {
			spin_unlock(&ts->esd_lock);
		}
		
	} else 
	{ // switch off esd
		if (ts->esd_running) 
		{
			ts->esd_running = 0;
			spin_unlock(&ts->esd_lock);
			BTL_DEBUG("bl_esd_switch cancelled");
			cancel_delayed_work_sync(&bl_esd_check_work);
		} else 
		{
			spin_unlock(&ts->esd_lock);
		}
	}
}

/*******************************************************
Function:
    Esd protect function.
    External watchdog added by meta, 2013/03/07
Input:
    work: delayed work
Output:
    None.
*******************************************************/
//extern void bl_sprdfb_panel_resume(); //lgj add for test
static void bl_esd_check_func(struct work_struct *work)
{
	//s32 i;
	s32 ret = 0;
	struct ts_info *ts = bl_ts;
	u8 esd_buf[2] = {0x7b, 0xff};
	//int samecount = 0;
	//int count = 0;
	u32 reg_value = 0;

	s32 ret_F9 = 0;
	u8 esd_buf_F9[4] = {0x0,0x0,0x0,0x0};

	u32 reg_value_F9 = 0;
	u32 *p_reg_value_F9 = NULL;	
	DEBUG();
	printk("bl_esd_check_func start ts->driver.suspend=%d,ts->bl_is_suspend=%d\n",ts->driver.suspend,ts->bl_is_suspend);
	//ts = bl_ts;

	if (ts->bl_is_suspend) {
		printk("bl_esd_check_func Esd suspended!\n");
		return;
	}

//	printk("lgj bl_esd_check_func, int_num =%d  = %d \n",int_num);
	printk("bl_esd_check_func reg_value=%d,recovery_count=%d\n",reg_value,recovery_count);
	printk("bl_esd_check_func esd_reset_num_0x99=%d,esd_reset_num_0x97=%d\n",esd_reset_num_0x99,esd_reset_num_0x97);
	
	
	//if(atomic_read(&ts->is_i2c_busy) != 1)
	{

		bl_i2c_lock(1);
		esd_buf[0] = 0x1;
		ret = bl_i2c_rxdata(bl_ts->driver.client, esd_buf, 2);
		reg_value = esd_buf[0];

		esd_buf_F9[0] = 0xF9;
		ret_F9 = bl_i2c_rxdata(bl_ts->driver.client, esd_buf_F9, 4);

		p_reg_value_F9 = (u32 *)(&esd_buf_F9[0]);
		reg_value_F9 = *p_reg_value_F9;

		//reg_value_F9 = esd_buf_F9;
		//reg_value_F9 = esd_buf_F9[0];

		run_num = run_num + 1;


		if(((ret < 0)&&(ret_F9 < 0))||(reg_value == 0x99)||(reg_value == 0x1)||(((run_num > 1)&&(reg_value_F9 == reg_value_F9_pre))))
		{
			esd_reset_num_0x99++;
			bl_recovery_reset();
			//esd_mode_kernel_flag = 1;


			#if 0
			bl_i2c_lock(1);
			ret = bl_write_reg(bl_ts->driver.client, BL_ESD_PROTECT_ADDR, 1);//esd_mode_kernel_flag);
			bl_i2c_lock(0);
			
			if(ret < 0)
			{	
				//BTL_DEBUG("bl_esd_check_func esd_check_mode BL_ESD_PROTECT_START_ADDR i2c error\n");
				//	return -1;
			}
			#endif
		}
		else{
			recovery_count = 0;
		}
		
		if(reg_value == 0x97)
		{
			esd_reset_num_0x97++;
			bl_recovery_reset_poweroff();
		}
		
		reg_value_F9_pre = reg_value_F9;	
		if(run_num>200) run_num = 2;	
		
		bl_i2c_lock(0);
	}//no reset 

	#if 0	
	//esd mode check start
	bl_i2c_lock(1);
	ret = bl_write_reg(bl_ts->driver.client, BL_ESD_PROTECT_ADDR, esd_mode_kernel_flag);
	bl_i2c_lock(0);
	if(ret < 0)
	{	
		printk("bl_esd_check_func esd_check_mode BL_ESD_PROTECT_START_ADDR i2c error\n");
		//return -1;
	}
	#endif
	
	if(!ts->bl_is_suspend) {
		queue_delayed_work(bl_esd_check_workqueue, &bl_esd_check_work, ts->clk_tick_cnt);
	} else {
		printk("Esd suspended!");
	}
	
	printk("bl_esd_check_func end\n");

	return;
}

static volatile int bl_poweron_flag = 1;

static int bl_poweron_read(struct seq_file *m, void *v)
{
	seq_printf(m, "%d\n", bl_poweron_flag);
	return 0;
}

static int bl_poweron_open(struct inode *inode, struct file *file)
{
	return single_open(file, bl_poweron_read, NULL);
}

static int bl_poweron_write(struct file *file, const char __user *buffer, size_t count, loff_t *pos)
{
    int len = 0, test1 = 0;
    char desc[32];

    len = (count < (sizeof(desc) - 1)) ? count : (sizeof(desc) - 1);
    if (copy_from_user(desc, buffer, len))
    {
        return 0;
    }
    desc[len] = '\0';

    if (sscanf(desc, "%d", &test1) == 1)
    {
        bl_poweron_flag = test1;
		BTL_DEBUG("bl_poweron_flag ok\n");
        return count;
    }
    else
    {
        BTL_DEBUG("bl_poweron_flag error\n");
    }

    return -EINVAL;
}

static const struct file_operations bl_poweron_fops = {
	.owner = THIS_MODULE,
	.open  = bl_poweron_open,
	.read  = seq_read,
	.write = bl_poweron_write,
};

static int create_bl_poweron_procfs(void)
{
	struct proc_dir_entry *dir = NULL;
	dir = proc_mkdir("blpoweron", NULL);

	if(!dir) {
		BTL_DEBUG("fail to create /proc/blpoweron/ @ %s()\n", __func__);
		return -ENOMEM;
	}

	proc_create("bl_power_on", 0666, dir, &bl_poweron_fops);

	return 0;
}

static int delete_bl_poweron_procfs(void)
{
	remove_proc_entry("/proc/blpoweron/bl_power_on", NULL); 
	return 0;
}

#ifdef	USE_VDD_PIN_POWEROFF
void bl_recovery_reset(void)
{
	//disable_irq_nosync(bl_ts->config_info.irq_number);
	disable_irq(bl_ts->config_info.irq_number);
	bl_ts_set_reset(0);
	bl_ts_set_wakeup(0);
	BL_PRINTF("bl_esd_check_func : bl_recovery_reset start recovery_count =%d \n",recovery_count);

	#ifdef BL_ESD_PROTECT
	//bl_esd_switch(bl_ts->driver.client, SWITCH_OFF);
	#endif

	DEBUG();

	//printk("___%s___%d___recovery_count=%d\n",__func__,__LINE__,recovery_count);
	//disable_irq_nosync(bl_ts->config_info.irq_number);
	//bl_ts_set_reset(0);
	//bl_ts_set_wakeup(0);

	if(recovery_count > 0)
	{
		esd_mode_kernel_flag = 1;	
	}

	if(recovery_count > 0 && reg_value != 0x99)
	{
		//if(bl_poweron_flag > 0)
		//regulator_disable(bl_ts->vdd);
	}

	msleep(50);
	if(recovery_count > 0 && reg_value != 0x99)	
	{	
		//if(bl_poweron_flag > 0)	
		//regulator_enable(bl_ts->vdd);
	}

	if(recovery_count > 0)
		recovery_count = 0;
	else
		recovery_count++;

	bl_ts_set_reset(1);
	bl_ts_set_wakeup(1);
	msleep(200);
	bl_ts_set_irq();
	enable_irq(bl_ts->config_info.irq_number);

	#ifdef BL_ESD_PROTECT
	//bl_esd_switch(bl_ts->driver.client, SWITCH_ON);
	#endif

	run_num = 0;
	BL_PRINTF("bl_esd_check_func : bl_recovery_reset end\n");
}


void bl_recovery_reset_poweroff(void)
{
	//disable_irq_nosync(bl_ts->config_info.irq_number);
	disable_irq(bl_ts->config_info.irq_number);
	bl_ts_set_reset(0);
	bl_ts_set_wakeup(0);
	BL_PRINTF("bl_esd_check_func : bl_recovery_reset_poweroff start\n");

	//printk("___%s___%d___recovery_count=%d\n",__func__,__LINE__,recovery_count);
	//disable_irq_nosync(bl_ts->config_info.irq_number);
	//bl_ts_set_reset(0);
	//bl_ts_set_wakeup(0);

	//regulator_disable(bl_ts->vdd);
	msleep(50);
	//regulator_enable(bl_ts->vdd);

	bl_ts_set_reset(1);
	bl_ts_set_wakeup(1);
	msleep(200);
	bl_ts_set_irq();
	enable_irq(bl_ts->config_info.irq_number);
	BTL_DEBUG("bl_esd_check_func : bl_recovery_reset_poweroff end\n");
}
#endif

#ifdef USE_RESET_PIN_POWEROFF
void bl_recovery_reset(void)
{
	//disable_irq_nosync(bl_ts->config_info.irq_number);
	disable_irq(bl_ts->config_info.irq_number);

	BL_PRINTF("bl_esd_check_func : bl_recovery_reset start recovery_count =%d \n",recovery_count);

	if(recovery_count > 0 && reg_value != 0x99)
	{
		gpio_direction_output(bl_ts->config_info.wakeup_gpio, 1);
		msleep(100);
		//gpio_set_value(bl_ts->config_info.wakeup_gpio, 0);
		gpio_direction_output(bl_ts->config_info.wakeup_gpio, 0);
		msleep(50);
		//gpio_set_value(bl_ts->config_info.wakeup_gpio, 1);
		gpio_direction_output(bl_ts->config_info.wakeup_gpio, 1);
	}
	else{
		
		gpio_direction_output(bl_ts->config_info.irq_gpio, 1);
		msleep(100);
		gpio_direction_output(bl_ts->config_info.irq_gpio, 0);
		msleep(50);
		gpio_direction_output(bl_ts->config_info.irq_gpio, 1);
		
	}

	if(recovery_count > 0)
		recovery_count = 0;
	else
		recovery_count++;

	msleep(200);
	bl_ts_set_irq();
	enable_irq(bl_ts->config_info.irq_number);
    #ifdef BTL_CTP_PROXIMITY_SENSOR
       if(atomic_read(&bl_ps_flag) == 1)
            TP_face_mode_switch_incall();
    #endif
	run_num = 0;
	BL_PRINTF("bl_esd_check_func : bl_recovery_reset end\n");
}


void bl_recovery_reset_poweroff(void)
{
	//disable_irq_nosync(bl_ts->config_info.irq_number);
	disable_irq(bl_ts->config_info.irq_number);

	BTL_DEBUG("bl_esd_check_func : bl_recovery_reset_poweroff start recovery_count =%d \n",recovery_count);

	gpio_direction_output(bl_ts->config_info.wakeup_gpio, 1);
	msleep(100);
	//gpio_set_value(bl_ts->config_info.wakeup_gpio, 0);
	gpio_direction_output(bl_ts->config_info.wakeup_gpio, 0);
	
	msleep(50);

	//gpio_set_value(bl_ts->config_info.wakeup_gpio, 1);
	gpio_direction_output(bl_ts->config_info.wakeup_gpio, 1);
	
	msleep(200);
	bl_ts_set_irq();
	enable_irq(bl_ts->config_info.irq_number);
     #ifdef BTL_CTP_PROXIMITY_SENSOR
       if(atomic_read(&bl_ps_flag) == 1)
            TP_face_mode_switch_incall();
    #endif
	
	run_num = 0;
	BL_PRINTF("bl_esd_check_func : bl_recovery_reset_poweroff end\n");
}
#endif
#endif //BL_ESD_PROTECT

int bl_ts_probe(struct i2c_client *client, const struct i2c_device_id *id)
{
	int err,ret;
       u8 value;
	//struct ts_info *ts;
	struct device *dev;

       ret = 0;
	DEBUG();
if(tp_flag == 1) return -1;

	bl_ts->config_info.ctp_used =0;
	bl_ts->driver.client = client;
	dev = &bl_ts->driver.client->dev;
	bl_ts->power_on = false;

	mutex_init(&bl_ts->i2c_lock);
	DEBUG();

	/* Request platform resources (gpio/interrupt pins) */
	ret = bl_ts_config(bl_ts);
	if(ret){
		dev_err(dev, "bl touch screen config Failed.\n");
		return -1;
	}
	bl_i2c_lock(1);
	ret = bl_read_reg(bl_ts->driver.client, 0xB8, &value);
	bl_i2c_lock(0);

	if (ret < 0 || value != BL_CHIP_ID)
	{
		bl_i2c_lock(1);
		ret = bl_get_chip_id(&value);
		bl_i2c_lock(0);
		BL_PRINTF("___%s() end____  line = %d,zxret = %d,%d\n", __func__,__LINE__,ret,value);
		if (ret < 0 || value != BTL_FLASH_ID)
		{
			//kfree(bl_ts);
			return -1;  //BTL IC detect fail
		}
	}
	
	/* Check I2C Functionality */
	err = i2c_check_functionality(client->adapter, I2C_FUNC_I2C);
	if ( !err ) {
		dev_err(dev, "Check I2C Functionality Failed.\n");
		goto I2C_CHECK_FUNCTION_FAIL;
	} 
       DEBUG();
	i2c_set_clientdata(client, bl_ts);
	bl_ts->driver.ts_thread = kthread_run(bl_ts_handler, bl_ts, DRIVER_NAME);
	//kthread_run(bl_ts_handler, (void *)bl_ts, DRIVER_NAME);
      BL_PRINTF("___%s() end____  line = %d,%d\n", __func__,__LINE__,IS_ERR(bl_ts->driver.ts_thread));
    
	if (IS_ERR(bl_ts->driver.ts_thread)) {
		err = PTR_ERR(bl_ts->driver.ts_thread);
		bl_ts->driver.ts_thread = NULL;
		dev_err(dev, "failed to create kernel thread: %d\n", err);
             BL_PRINTF("failed to create kernel thread: %d\n", err);
		goto ERR_CREATE_TS_THREAD;
	}
	#if(defined(CONFIG_I2C_SPRD) || defined(CONFIG_I2C_SPRD_V1))
	//sprd_i2c_ctl_chg_clk(client->adapter->nr, 200000);
	//sprd_i2c_ctl_chg_clk(client->adapter->nr, 400000);
	#endif
	
	device_create_file(&client->dev, &dev_attr_reg);
	device_create_file(&client->dev, &dev_attr_fwupdate);
//TINNO DEGIN
//WJ ADD FOR FTM FORCE UPDATE
       device_create_file(&client->dev, &dev_attr_force_update);
//TINNO END
	device_create_file(&client->dev, &dev_attr_argchecksum);
	device_create_file(&client->dev, &dev_attr_powerstate);
	device_create_file(&client->dev, &dev_attr_apkdebug);
	device_create_file(&client->dev, &dev_attr_kernelversion);
       device_create_file(&client->dev, &dev_attr_irqstatus);

//add for TinnoProductInfo
#ifdef CONFIG_TINNO_PRODUCT_INFO
    {
        int get_btl_tp_fw_info(char *buf, void *arg0);
        FULL_PRODUCT_DEVICE_CB(ID_TP, get_btl_tp_fw_info, NULL);
    }
#endif
	tp_flag = 1;
	BL_PRINTF("___%s() end____  line = %d\n", __func__,__LINE__);
	
	return 0;
	
ERR_CREATE_TS_THREAD:
I2C_CHECK_FUNCTION_FAIL:
	kfree(bl_ts);

//ALLOCATE_MEMORY_FAIL:
	//i2c_unregister_device(client);	
       DEBUG();
	return -1;
}

#ifdef CONFIG_TINNO_PRODUCT_INFO
//*#0661#

char *tpd_get_fw_vendor_name(void){


  return "YIXING";


	
  }

int tpd_get_fw_version(void)
{
  	u8 fwverdata[2];
	int ret_FW = 0;
	fwverdata[0] = BL_FWVER_REG;
	
	bl_i2c_lock(1);
	ret_FW = bl_i2c_rxdata(bl_ts->driver.client, fwverdata, 2);
	bl_i2c_lock(0);

        BL_PRINTF("btl geroge bl_fw: %d,ret_FW = %d\n", fwverdata[1],ret_FW);
	return fwverdata[1];

}
int get_btl_tp_fw_info(char *buf, void *arg0) 
{
    return sprintf(buf, 
        "%s-%s-%s-%x",
        tpd_get_fw_vendor_name(),
        CONFIG_PROJECT,
        DRIVER_NAME,
        tpd_get_fw_version());
}
#endif


static const struct dev_pm_ops bl_ts_pm_ops = {
	#if (!defined(CONFIG_ADF) && !defined(CONFIG_HAS_EARLYSUSPEND))
	.suspend = bl_ts_suspend,
	.resume = bl_ts_resume,
	#endif
};
 
#ifdef CONFIG_OF
static struct of_device_id btl_match_table[] = {
	{.compatible = "btl,btl_ts",},
	{},
};
#else
#define btl_match_table NULL
#endif

struct i2c_driver bl_ts_driver  = {
	
	.driver = {
		.owner	= THIS_MODULE,  
		.name	= DRIVER_NAME,
		.of_match_table = btl_match_table,

		#ifdef CONFIG_PM
		//.pm = &bl_ts_pm_ops,  
		#endif
	},
	.id_table	= bl_ts_id,
	.probe      = bl_ts_probe,

	/*#ifndef CONFIG_HAS_EARLYSUSPEND
	.suspend	= bl_ts_suspend,
	.resume	    = bl_ts_resume,
	#endif*/

	.remove 	= bl_ts_remove,
};



int __init bl_ts_init(void)
{
	//DEBUG();
	
	#ifdef BL_ESD_PROTECT
	int ret;
	ret =create_bl_poweron_procfs();
	if(ret){
		BTL_DEBUG("failed to /proc/blpoweron \n");
	}
	#endif
	
	return i2c_add_driver(&bl_ts_driver);

}

void __exit bl_ts_exit(void)
{
	DEBUG();
	
	#ifdef BL_ESD_PROTECT
	delete_bl_poweron_procfs();
	#endif
	
	i2c_del_driver(&bl_ts_driver);
	
}

module_init(bl_ts_init);
module_exit(bl_ts_exit);

MODULE_AUTHOR("www.blestech.com,yangdechu@bestech.com");
MODULE_DESCRIPTION("Betterlife touchscreen driver");
MODULE_LICENSE("GPL");



