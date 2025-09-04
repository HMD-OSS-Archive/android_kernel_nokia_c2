#ifndef	_BL_TS_H_ 
#define	_BL_TS_H_ 

#include <linux/gpio.h>
#ifdef CONFIG_HAS_EARLYSUSPEND
#include <linux/earlysuspend.h>
#endif

#define		BL8XXX_60		0xff//bl86XX,bl8878
#define		BL8XXX_61		0x02//bl8858,bl8868
#define		BL8XXX_63		0x03//bl8818,bl8128,bl8138
#define		BL6XXX			0x04//bl6090.bl6130,bl6280,bl6360, //bl6390
#define 	       BTL_FLASH_ID	0x20

#define 	BL_KERNEL_VERSION 	"2018-5-21-18-00"
#define 	MULTI_PROTOCOL_TYPE_B 	(0)

#define CONFIG_PROJECT "K210"
/***************BetterLife TS config**********************/

#define		TS_CHIP			BL6XXX//BL8XXX_63//BL8XXX_60//BL8XXX_61//

#if(TS_CHIP != BL6XXX)
#define 	TS_I2C_SPEED		400000	    //Hz
#else
#define 	TS_I2C_SPEED		200000	    //Hz
#endif


#define		WAKEUP_GPIO		RK30_PIN4_PD0
#define		IRQ_GPIO		RK30_PIN4_PC2

#define		MAX_X_RES		480
#define		MAX_Y_RES		960	

#define		I2C_BUS_NUM		0x02

#if(TS_CHIP != BL6XXX)
#define		BL_FW_I2C_ADDR		0x28 
#else
#define		BL_FW_I2C_ADDR		0x2D
#endif

#define		XY_SWAP_ENABLE		0
#define		X_REVERSE_ENABLE	0
#define		Y_REVERSE_ENABLE	0


#define		DEBUG_ENABLE		0
#define		TS_PS_DEBUG_MSG		0

#define		FW_UPDATE_ENABLE	1


#if(TS_CHIP != BL6XXX)
#define		MAX_POINT_NUM		5
#else
#define		MAX_POINT_NUM		2
#endif



/********poweron & resume  check i2c*******/
//#define		BL_CTP_CHECK_IC_READY

/**********esd protect config*********/
#define 	BL_ESD_PROTECT

#ifdef		BL_ESD_PROTECT

#define 	SWITCH_OFF 		(0)
#define 	SWITCH_ON 		(1)
#define		BL_ESD_PROTECT_ADDR	0xAF
//#define 	USE_VDD_PIN_POWEROFF
#define 	USE_RESET_PIN_POWEROFF

#endif


/*****ac/usb power detect config*******/

#define		AC_USB_POWER_DETECT_ENABLE
#define		POLLING_TIME			3000//ms

#define		AC_POWER_ONLINE_STATUS_PATH	"/sys/class/power_supply/ac/online"
#define		USB_POWER_ONLINE_STATUS_PATH	"/sys/class/power_supply/usb/online"
#define		BATTERY_CHARGE_STATUS_PATH	"/sys/class/power_supply/battery/status"
#define		BATTERY_CAPACITY_LEVEL_PATH	"/sys/class/power_supply/battery/capacity"


/************vkeys config**************/
//#define 	TOUCH_VIRTUAL_KEYS

//#define	HAVE_TOUCH_KEY
#ifdef		HAVE_TOUCH_KEY
#define		KEY_NUM				3
#define		VKEYS_CODE			{KEY_BACK,KEY_HOMEPAGE,KEY_MENU}//{key1,key2,key3,key4}
						//rule:x0<=x1,y0<=y1
#define		VKEYS_DIM			{{80 ,900 ,80 ,900},{240, 900 ,240 ,900},{400 ,900 ,400, 900}}
#endif
		
/***********proximity config**********/
#if defined(CONFIG_NO_ALSPS_TP_PS)
#define 	BTL_CTP_PROXIMITY_SENSOR
#endif

#ifdef		BTL_CTP_PROXIMITY_SENSOR

#define	BTL_CTP_PROXIMITY_MODE_REG		0xB0
#define	BTL_CTP_PROXIMITY_FLAG_REG		0xB1
#define	BTL_CTP_PROXIMITY_NEAR			0xC0
#define	BTL_CTP_PROXIMITY_LEAVE			0xE0

#if 	TS_PS_DEBUG_MSG
#define 	BL_PS_DBG(format, ...)		printk(KERN_INFO "BL " format "\n", ## __VA_ARGS__)
#else
#define 	BL_PS_DBG(format, ...)
#endif

#define 	BL_PS_DEVICE 		"epl2182_pls"
#define 	BL_PS_INPUT_DEV		"proximity"

#define 	LTR_IOCTL_MAGIC 	0x1C
#define 	LTR_IOCTL_GET_PFLAG  	_IOR(LTR_IOCTL_MAGIC, 1, int)
#define 	LTR_IOCTL_GET_LFLAG  	_IOR(LTR_IOCTL_MAGIC, 2, int)
#define 	LTR_IOCTL_SET_PFLAG  	_IOW(LTR_IOCTL_MAGIC, 3, int)
#define 	LTR_IOCTL_SET_LFLAG  	_IOW(LTR_IOCTL_MAGIC, 4, int)
#define 	LTR_IOCTL_GET_DATA  	_IOW(LTR_IOCTL_MAGIC, 5, unsigned char)
#define 	LTR_IOCTL_GET_CHIPINFO  _IOR(LTR_IOCTL_MAGIC, 6, char)
#endif

/*************Betterlife ic update***********/
#define 	BL_AUTO_UPDATE_FARMWARE
#ifdef		BL_AUTO_UPDATE_FARMWARE

#define 	BL_CHIP_ID		(0x63)
#define 	BL_CHIPINFO_BASE_OFFSET	(0x200)
#define 	BL_CHIP_ID_OFFSET	(BL_CHIPINFO_BASE_OFFSET+ 0)
#define 	BL_FWVER_MAIN_OFFSET	(BL_CHIPINFO_BASE_OFFSET + 0x2a)
#define 	BL_FWVER_ARGU_OFFSET	(BL_CHIPINFO_BASE_OFFSET + 0x2b)
#define 	BL_FACTORY_ID_OFFSET	(BL_CHIPINFO_BASE_OFFSET + 0x2c)

#define 	BL_CHIP_ID_REG		(0xb8)
#define 	BL_FWVER_REG		(0xb6)

#endif



/**********gesture value config************/
//#define 	BL_CTP_GESTURE_ENABLE
#ifdef	BL_CTP_GESTURE_ENABLE

#define 	BL_U_LEFT					0x0D
#define 	BL_U_RIGHT					0x0E
#define 	BL_U_UP						0x0F
#define 	BL_U_DOWN					0x10
#define		BL_MOVE_UP					0x15
#define 	BL_MOVE_DOWN				0x02
#define 	BL_MOVE_LEFT				0x03
#define 	BL_MOVE_RIGHT				0x04
#define 	BL_O_GEST					0x07
#define 	BL_E_GEST					0x08
#define 	BL_M_GEST					0x06
#define 	BL_W_GEST					0x05
#define 	BL_S_GEST					0x0a
#define 	BL_V_LEFT					0x11
#define 	BL_V_RIGHT					0x12
#define 	BL_V_UP						0x13
#define 	BL_V_DOWN					0x14
#define 	BL_C_GEST					0x09
#define 	BL_Z_GEST					0x0b
#define 	BL_DOUBLE__CLICK			0x0c

#define 	BL_KEY_GESTURE_U			KEY_U
#define 	BL_KEY_GESTURE_UP			KEY_UP
#define 	BL_KEY_GESTURE_DOWN			KEY_DOWN
#define 	BL_KEY_GESTURE_LEFT			KEY_LEFT
#define		BL_KEY_GESTURE_RIGHT		KEY_RIGHT
#define 	BL_KEY_GESTURE_O			KEY_O
#define 	BL_KEY_GESTURE_E			KEY_E
#define 	BL_KEY_GESTURE_M			KEY_M
//#define 	BL_KEY_GESTURE_L			KEY_L
#define 	BL_KEY_GESTURE_W			KEY_W
#define 	BL_KEY_GESTURE_S			KEY_S
#define 	BL_KEY_GESTURE_V			KEY_V
#define 	BL_KEY_GESTURE_C			KEY_C
#define 	BL_KEY_GESTURE_Z			KEY_Z



/*********gesture resume config**********/
//#define		GESTURE_RESUME_ENABLE
#ifdef		GESTURE_RESUME_ENABLE
#define		GESTURE_RESUME_KEY	KEY_POWER//KEY_WAKEUP//
#endif
#endif



/***************BetterLife TS config end**********************/


#define 	BTL_VTG_MIN_UV		2600000
#define 	BTL_VTG_MAX_UV		3300000
#define 	BTL_I2C_VTG_MIN_UV	1800000
#define 	BTL_I2C_VTG_MAX_UV	1800000
#define 	BTL_VDD_LOAD_MIN_UA	0
#define 	BTL_VDD_LOAD_MAX_UA	10000
#define 	BTL_VIO_LOAD_MIN_UA	0
#define 	BTL_VIO_LOAD_MAX_UA	10000



#define 	DOWN		0x00//00b
#define 	UP			0x01//01b
#define 	CONTACT		0x02//10b

/*BetterLife ts driver name*/
#define DRIVER_NAME		"BL6390"

#define	LOG_BTL_TAG			"Betterlife_ts"

#if  (DEBUG_ENABLE)
#define 	DEBUG()				printk("___%s___%d___\n",__func__,__LINE__);
#define 	BTL_DEBUG(fmt,arg...)		printk(KERN_EMERG "<btl-dbg>[%s:%d]"fmt"\n",__func__, __LINE__, ##arg);
						
#define 	XY_DEBUG(id,event,x,y)	printk(KERN_EMERG "id = %d,event = %d,X = %d,Y = %d\n",id,event,x,y);
#else   
#define		DEBUG() 
#define 	XY_DEBUG(id,event,x,y)
#define 	BTL_DEBUG(fmt,arg...)
#endif


#define		BL_PRINTF(...)		printk(LOG_BTL_TAG ":" __VA_ARGS__)


struct xy_data {
	
	unsigned char	xh : 4;			// X coordinate High
	unsigned char	reserved : 2;	// reserved 
	unsigned char	event : 2;		// Action information, 00b: Down; 01b: Up ; 10b: contact/move; 11b:reserved
	unsigned char	xl;				// X coordinate Low
	unsigned char	yh : 4;			// Y coordinate High
	unsigned char	id : 4;			//ID information, from 0 to MAX_POINT_NUM-1
	unsigned char	yl;				// Y coordinate Low
	
	unsigned char	weight;			// Touch weight/Pressure
	unsigned char	area;			// Touch area	
};

struct ts_xy_data {

	#if(TS_CHIP != BL6XXX)
	unsigned char	reserve;		// reserve
	#endif

	unsigned char	gesture;		// gesture
	unsigned char	point_num;		//touch point num
	struct xy_data 	point[MAX_POINT_NUM];
};

#ifdef	HAVE_TOUCH_KEY
struct vkeys_value{
	
	unsigned short code;//keycode
	int x0;	//left;
	int y0;	//top;
	int x1;	//right;
	int y1;	//bottom;
};

struct ts_vkeys{

	unsigned char num;
	unsigned char press;
	unsigned char release;
	struct vkeys_value value[KEY_NUM];
};
#endif

struct ts_driver{

	
	struct i2c_client *client;

	/* input devices */
	struct input_dev *input_dev;			

	#ifdef BTL_CTP_PROXIMITY_SENSOR
	struct input_dev *ps_input_dev;
	#endif

	struct proc_dir_entry *proc_entry;	

	struct task_struct *ts_thread;
	struct delayed_work dwork;

	#ifdef CONFIG_HAS_EARLYSUSPEND
	struct early_suspend early_suspend;
	#endif

	unsigned char suspend;		//1:suspend,0:resume
	unsigned char ac_usb_power_online;
	unsigned char gesture_resume;
	unsigned char charging;
	unsigned char debug;
	
};

struct ts_config_info{      
        
	unsigned int	wakeup_gpio;
	unsigned int	rst_gpio;
	unsigned int	irq_gpio;
	unsigned int	irq_number;   
	unsigned int	max_x_res;
	unsigned int	max_y_res;
	unsigned char	max_point_number;
	unsigned char	i2c_bus_number; 	
	unsigned char	x_revert;
	unsigned char	y_revert;
	unsigned char	xy_exchange;  
	unsigned char	ctp_used;
};


struct ts_chip_info{      
        
	unsigned char	chip_id; 
	unsigned char	pj_id;            
};

struct	ts_info{
	
	unsigned char dev_id;
	struct ts_driver	driver;
	struct ts_config_info	config_info;
	struct ts_chip_info	chip_info;
	struct ts_xy_data	xy_data;

	#ifdef	HAVE_TOUCH_KEY
	struct ts_vkeys		vkeys;
	#endif

	struct regulator *vdd;
	struct regulator *avdd;
	struct regulator *vcc_i2c;
	char *vdd_name;
	bool power_on;

	#ifdef BTL_CTP_PROXIMITY_SENSOR
	unsigned char	ps_value;
	#endif

	#ifdef BL_ESD_PROTECT
	spinlock_t esd_lock;
	u8  esd_running;
	u32 clk_tick_cnt;
	#endif

	u8 bl_is_suspend;
       bool have_virtualkey;
	int virtualkeys[12];
	int is_apk_debug;
	atomic_t is_i2c_busy;
	wait_queue_head_t debug_queue;
	int debug_sync_flag;
	struct mutex i2c_lock;
    #if defined(CONFIG_ADF)
      struct notifier_block fb_notif;
    #elif defined(CONFIG_HAS_EARLYSUSPEND)
      struct early_suspend early_suspend;
    #endif
};


int bl_init_chip(struct ts_info *bl_ts);
int bl_chip_switch_mode(unsigned char mode);
int bl_send_power_state(unsigned char power_state);
int bl_update_flash(unsigned char force_update,u8 *pfwbin,int fwsize);
int btl_fw_upgrade_with_app_file(struct i2c_client *client, char *firmware_name);
//TINNO DEGIN
//WJ ADD FOR FTM FORCE UPDATE
int bl_force_update_fw(void);
//TINNO END
void bl_ts_set_wakeup(unsigned char level);
void bl_ts_set_irq(void);
int bl_update_fw(struct ts_info *ts);
int bl_i2c_rxdata(struct i2c_client *client,char *rxdata, int length);
int bl_get_chip_id(__u8 *buf);

#endif

