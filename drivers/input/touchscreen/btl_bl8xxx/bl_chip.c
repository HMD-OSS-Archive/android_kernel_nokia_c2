
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/types.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/interrupt.h>


#include "bl_ts.h"
#include "bl_chip.h"
#include "bl_fw.h"




#if(TS_CHIP == BL8XXX_60)
#define SET_IRQ			
#else
#define SET_IRQ			bl_ts_set_irq()
#endif

#define SET_WAKEUP_HIGH		gpio_direction_output(bl_ts->config_info.irq_gpio, 1)
#define SET_WAKEUP_LOW		gpio_direction_output(bl_ts->config_info.irq_gpio, 0)


#define	BL_ENABLE_IRQ		enable_irq(bl_ts->config_info.irq_number)	
#define	BL_DISABLE_IRQ		disable_irq(bl_ts->config_info.irq_number)


//static struct ts_info *ts = NULL;
//static u8 *fw_bin = NULL;
//static int FW_SIZE = 0;

static u8 chip_id = 0;
static int bl_i2c_transfer(__u8 i2c_addr, __u8 *buf, __u16 len,__u8 rw)
{
	struct i2c_msg msgs[1];
	int ret;

	DEBUG();
	
	msgs[0].addr = i2c_addr;
	msgs[0].flags = rw & 0x01;  	// 0x00: write 0x01:read 
	msgs[0].len = len;
	msgs[0].buf = buf;		//transfer buf
	//msgs[0].scl_rate = TS_I2C_SPEED;//only for rockchip platform

	ret = i2c_transfer(bl_ts->driver.client->adapter, msgs, 1);
	//if(ret != 2){
	if(ret < 0){
		BTL_DEBUG("___%s:btl i2c transfer error___\n",__func__);
		return -1;
	}

	return 0;
}

/*
static int bl_fw_transfer(__u8 i2c_addr,__u8 reg_addr, __u8 *buf, __u16 len,__u8 rw)
{
	int ret;
		
	DEBUG();

	ret = bl_i2c_transfer(i2c_addr, &reg_addr,1,I2C_WRITE);
	if(ret < 0){
		BL_PRINTF("___%s:i2c write fw error___\n",__func__);
		return -1;
	}
	
	ret = bl_i2c_transfer(i2c_addr, buf,len,rw);
	if(ret < 0){
		BL_PRINTF("___%s:i2c read fw error___\n",__func__);
		return -1;
	}

	return 0;
}*/


static int bl_read_fw(__u8 i2c_addr,__u8 reg_addr, __u8 *buf, __u16 len)
{
	struct i2c_msg msgs[2];
	int ret;

	DEBUG();

	msgs[0].addr = i2c_addr;
	msgs[0].flags = 0x00;  	// 0x00: write 0x01:read 
	msgs[0].len = 1;
	msgs[0].buf = &reg_addr;		//transfer buf
	//msgs[0].scl_rate = TS_I2C_SPEED;//only for rockchip platform

	msgs[1].addr = i2c_addr;
	msgs[1].flags = 0x01;  	// 0x00: write 0x01:read 
	msgs[1].len = len;
	msgs[1].buf = buf;		//transfer buf
	//msgs[1].scl_rate = TS_I2C_SPEED;//only for rockchip platform

	ret = i2c_transfer(bl_ts->driver.client->adapter, msgs, 2);
	//if(ret != 2){
	if(ret < 0){
		BL_PRINTF("___%s:i2c transfer error___\n",__func__);
		return -1;
	}


	return 0;
}


# if 0
static int bl_flash_transfer(__u8 cmd,__u16 flash_start_addr, __u8 *buf, __u16 len,__u8 rw)
{
	unsigned char cmd_buf[6];
	unsigned short flash_end_addr;
	int ret;
		
	DEBUG();
	
	if(!len){
		BL_PRINTF("___write flash len is 0x00,return___\n");
		return -1;	
	}

	flash_end_addr = flash_start_addr + len -1;

	if(flash_end_addr >= MAX_FLASH_SIZE){
		BL_PRINTF("___write flash end addr is overflow,return___\n");
		return -1;	
	}

	cmd_buf[0] = cmd;
	cmd_buf[1] = ~cmd;
	cmd_buf[2] = flash_start_addr >> 0x08;
	cmd_buf[3] = flash_start_addr & 0xff;
	cmd_buf[4] = flash_end_addr >> 0x08;
	cmd_buf[5] = flash_end_addr & 0xff;

	ret = bl_i2c_transfer(BL_FLASH_I2C_ADDR, cmd_buf,6,I2C_WRITE);
	if(ret < 0){
		BL_PRINTF("___%s:i2c write flash error___\n",__func__);
		return -1;
	}
	
	ret = bl_i2c_transfer(BL_FLASH_I2C_ADDR, buf,len,rw);
	if(ret < 0){
		BL_PRINTF("___%s:i2c read flash error___\n",__func__);
		return -1;
	}
	
	return 0;
}

#endif

static int bl_write_flash(__u8 cmd,__u16 flash_start_addr, __u8 *buf, __u16 len)
{
	struct i2c_msg msgs[1];
	unsigned char cmd_buf[6+I2C_TRANSFER_WSIZE];
	unsigned short flash_end_addr;
	int ret;
		
	//DEBUG();
	
	if(!len){
		BL_PRINTF("___ btl write flash len is 0x00,return___\n");
		return -1;	
	}

	flash_end_addr = flash_start_addr + len -1;

	if(flash_end_addr >= MAX_FLASH_SIZE){
		BL_PRINTF("___btl write flash end addr is overflow,return___\n");
		return -1;	
	}

	cmd_buf[0] = cmd;
	cmd_buf[1] = ~cmd;
	cmd_buf[2] = flash_start_addr >> 0x08;
	cmd_buf[3] = flash_start_addr & 0xff;
	cmd_buf[4] = flash_end_addr >> 0x08;
	cmd_buf[5] = flash_end_addr & 0xff;

	memcpy(&cmd_buf[6],buf,len);

	msgs[0].addr = BL_FLASH_I2C_ADDR;
	msgs[0].flags = 0x00;  	// 0x00: write 0x01:read 
	msgs[0].len = 6+len;
	msgs[0].buf = cmd_buf;		//transfer buf
	//msgs[0].scl_rate = TS_I2C_SPEED;//only for rockchip platform


	ret = i2c_transfer(bl_ts->driver.client->adapter, msgs, 1);
	//if(ret != 2){
	if(ret < 0){
		BL_PRINTF("___%s:btl i2c transfer error___\n",__func__);
		return -1;
	}

	return 0;
}




static int bl_erase_flash(void)
{
	unsigned char cmd[2];
	
	DEBUG();
	
	cmd[0] = ERASE_ALL_MAIN_CMD; 
	cmd[1] = ~cmd[0];

	return bl_i2c_transfer(BL_FLASH_I2C_ADDR,cmd, 0x02,I2C_WRITE);	
}

#if 0
//Don't use this function
static int bl_stop_flash(void)
{
	
#if(TS_CHIP == BL8XXX_61)
	unsigned char cmd[14];
	unsigned char i;
	DEBUG();

	cmd[0] = WRITE_RAM_CMD; 
	cmd[1] = ~cmd[0];
	cmd[2] = 0x00;
	cmd[3] = 0x00;
	cmd[4] = 0x00;
	cmd[5] = 0x07;

	for(i=0;i<8;){
		cmd[i+6] = 0x80;
		cmd[i+7] = 0xef;
		i += 2;
	}
	return bl_i2c_transfer(BL_FLASH_I2C_ADDR,cmd, 14,I2C_WRITE);	
#else
	DEBUG();
	return 0;
#endif

}
#endif

static int bl_download_fw(u8 *pfwbin,int fwsize)
{
	unsigned int i;
	unsigned short size,len;
	unsigned short addr;

	DEBUG();
	if(bl_erase_flash()){
		BL_PRINTF("___btl erase flash fail___\n");
		return -1;
	}
	mdelay(250);
	SET_WAKEUP_HIGH;
	mdelay(50);
	SET_WAKEUP_LOW;
	mdelay(50);

	for(i=0;i<fwsize;)
	{
		size = fwsize - i;
		if(size > I2C_TRANSFER_WSIZE){
			len = I2C_TRANSFER_WSIZE;
		}else{
			len = size;
		}

		#if(TS_CHIP == BL8XXX_60)
		if (i >= 0x4000){
	        	addr = i & 0x3fff;
		}else {
	        	addr = i | 0x4000;
		}
		#else
		addr = i;
		#endif
	
		//if(bl_flash_transfer(WRITE_MAIN_CMD,addr, (__u8 *)&fwbin[i],len,I2C_WRITE)){
		if(bl_write_flash(WRITE_MAIN_CMD,addr, (__u8 *)&pfwbin[i],len)){
                    BL_PRINTF("___btl bl_write_flash___\n");
			return -1;
		}
		i += len;
		mdelay(150);
	}

	return 0;	
}


static int bl_get_fw_checksum(unsigned short *fw_checksum)
{
	unsigned char buf[3];
	unsigned char checksum_ready = 0;
	int retry = 5;
	int ret = 0x00;

	DEBUG();

	buf[0] = CHECKSUM_CAL_REG;
	buf[1] = CHECKSUM_CAL;
	
	mdelay(FW_CHECKSUM_DELAY_TIME);
	
	while(retry--)
	{
		ret = bl_i2c_transfer(bl_ts->driver.client->addr, buf,2,I2C_WRITE);
		if(ret < 0){
			BL_PRINTF("___%s:write checksum cmd error___\n",__func__);
			mdelay(30);
		}else{
			break;
		}
	}
	

	mdelay(FW_CHECKSUM_DELAY_TIME);
	
	ret = bl_read_fw(bl_ts->driver.client->addr,CHECKSUM_REG, buf, 3);
	if(ret < 0){
		BL_PRINTF("___%s:read checksum error___\n",__func__);
		return -1;
	}

	checksum_ready = buf[0];

	retry = 5;
	while((retry--) && (checksum_ready != CHECKSUM_READY))
	{

		mdelay(50);
		ret = bl_read_fw(bl_ts->driver.client->addr,CHECKSUM_REG, buf, 3);
		if(ret < 0){
			BL_PRINTF("___%s:read checksum error___\n",__func__);
			return -1;
		}

		checksum_ready = buf[0];
	}
	
	if(checksum_ready != CHECKSUM_READY){
		BL_PRINTF("___%s:read checksum fail___\n",__func__);
		return -1;
	}
	*fw_checksum = (buf[1]<<8)+buf[2];

	return 0;
}

//bin文件的checksum
static int bl_get_bin_checksum(unsigned char* fwbin, int fwlen, unsigned short* p_bin_checksum)
{
	int i = 0;

	unsigned char*  p_fw = (unsigned char*)fwbin;
	unsigned short  bin_checksum = 0;

	for(i = 0; i < fwlen; i++)
	{
		bin_checksum += p_fw[i];
	}
	for(i = fwlen; i < MAX_FLASH_SIZE; i++)
	{
		bin_checksum += 0xff;
	}

	*p_bin_checksum = bin_checksum;
	return 0;
}


#if(FW_UPDATE_ENABLE)
int bl_update_flash(unsigned char update_type, u8 *pfwbin,int fwsize)
{
	unsigned short fw_checksum = !BIN_CHECKSUM;
	unsigned short bin_checksum = 0x0;
	int retry = 0;
	int ret = 0;

	DEBUG();
	
	//fw_bin = pfwbin;
	//FW_SIZE = fwsize;

	ret = bl_get_fw_checksum(&fw_checksum);
	if(ret < 0)
	{
		BL_PRINTF("___fw update start bl_get_fw_checksum error\n");
		//return -1;
	}
   
	
	if(update_type == INIT_UPDATE)//probe .h update
	{
		BL_PRINTF("___fw update start .h init,fw checksum = 0x%x,bin checksum = 0x%x___\n",fw_checksum, BIN_CHECKSUM);
	}
	else if(update_type == BIN_UPDATE)//sys/class/i2c-adapter/i2c-x/fwupdate update
	{
		ret = bl_get_bin_checksum(pfwbin, fwsize, &bin_checksum);
		BL_PRINTF("___fw update start sys fwupdate ,fw_checksum=0x%x,bin_checksum = 0x%x___\n",fw_checksum, bin_checksum);
	}else{
		BL_PRINTF("___fw update start error update type\n");
		return -1;
	}

	SET_WAKEUP_HIGH;
	retry =3;
	while((retry--)&&(((update_type == INIT_UPDATE)&&(fw_checksum != BIN_CHECKSUM))||((update_type == BIN_UPDATE)&&(bin_checksum != fw_checksum))))
	{

		SET_WAKEUP_LOW;

		mdelay(50);
		ret = bl_download_fw(pfwbin,fwsize);
		if(ret<0)
		{
			BL_PRINTF("___fw update start bl_download_fw error retry=%d\n",retry);
			continue;
		}
		
		mdelay(50);

        SET_WAKEUP_HIGH;
	
		mdelay(200);

		ret = bl_get_fw_checksum(&fw_checksum);
		if(ret < 0)
		{
			BL_PRINTF("___fw update start bl_download_fw bl_get_fw_checksum error");
		}
	}
	
	BL_PRINTF("___fw update end,fw checksum = 0x%x,bin checksum =0x%x, BIN_CHECKSUM = 0x%x___\n",fw_checksum, bin_checksum, BIN_CHECKSUM);

	if(((update_type == INIT_UPDATE)&&(fw_checksum != BIN_CHECKSUM))||(((update_type == BIN_UPDATE)&&(bin_checksum != fw_checksum)))){
		BL_PRINTF("___fw update fail___\n");
		return -1;
	}

	BL_PRINTF("___fw update success___\n");	
	
	return 0;
}

//TINNO DEGIN
//WJ ADD FOR FTM FORCE UPDATE
int bl_force_update_flash(u8 *pfwbin,int fwsize)
{
	unsigned short fw_checksum = !BIN_CHECKSUM;
	int retry = 0;
	int ret = 0;
	DEBUG();
	
	SET_WAKEUP_HIGH;
	retry =3;
	while((retry--)&&(fw_checksum != BIN_CHECKSUM))
	{
		SET_WAKEUP_LOW;
		mdelay(50);
		ret = bl_download_fw(pfwbin,fwsize);
		if(ret<0)
		{
			BL_PRINTF("___force update start bl_download_fw error retry=%d\n",retry);
			continue;
		}
		
		mdelay(50);

        SET_WAKEUP_HIGH;
	
		mdelay(200);
		ret = bl_get_fw_checksum(&fw_checksum);
		if(ret < 0)
		{
			BL_PRINTF("___force update start bl_download_fw bl_get_fw_checksum error");
		}
	}
	
	BL_PRINTF("___force update end,fw checksum = 0x%x,BIN_CHECKSUM = 0x%x___\n",fw_checksum, BIN_CHECKSUM);

	if(fw_checksum != BIN_CHECKSUM){
		BL_PRINTF("___force update fail___\n");
		return -1;
	}

	BL_PRINTF("___force update success___\n");	
	
	return 0;
}
//TINNO END
#endif

int bl_get_chip_id(__u8 *buf)
{
	unsigned char cmd[3];
	int ret = 0x00;
	int retry = 3;
		
	DEBUG();
	SET_WAKEUP_LOW;
	mdelay(50);
	cmd[0] = RW_REGISTER_CMD;
	cmd[1] = ~cmd[0];
	cmd[2] = CHIP_ID_REG;

	while(retry --)
	{
		ret = bl_i2c_transfer(BL_FLASH_I2C_ADDR, cmd,3,I2C_WRITE);
		if(ret < 0){
			BL_PRINTF("___%s:i2c write flash error___\n",__func__);
			mdelay(30);
		}else{
			break;
		}
	}
	
	ret = bl_i2c_transfer(BL_FLASH_I2C_ADDR, buf,1,I2C_READ);
	if(ret < 0){
		BL_PRINTF("___%s:i2c read flash error___\n",__func__);
		goto GET_CHIP_ID_ERROR;
	}

GET_CHIP_ID_ERROR:
	SET_WAKEUP_HIGH;
	mdelay(20);
	
	return ret;
}

/*
static int bl_get_pj_id(unsigned char *buf)
{
	DEBUG();
	return bl_read_fw(bl_ts->driver.client->addr,PJ_ID_REG, buf, 1);
}
*/
int bl_send_power_state(unsigned char power_state)
{
	unsigned char buf[2];

	DEBUG();
	
	if(bl_ts == NULL){
		return -1;
	}
	buf[0] = AC_REG;
	buf[1] = power_state;
	return bl_i2c_transfer(bl_ts->driver.client->addr, buf, 2,I2C_WRITE);
}


int bl_chip_switch_mode(unsigned char mode)
{
	unsigned char buf[2];

	DEBUG();
	
	if(bl_ts == NULL){
		return -1;
	}
	buf[0] = LPM_REG;
	buf[1] = mode;
	return bl_i2c_transfer(bl_ts->driver.client->addr, buf, 2,I2C_WRITE);
}

int bl_init_chip(struct ts_info *bl_ts)
{
	#if 0 // lgj add for test
	unsigned char buf[3];
	#if(FW_UPDATE_ENABLE)
	int ret;
	#endif
	
	DEBUG();
	
	ts = bl_ts;
	if(ts == NULL){
		return -1;
	}

	#endif	

	return 0;
}


// ****************************************************************************
// fs/apk interface function define/declaration
// ****************************************************************************

//cmd|i2c_addr|data_len|ndata
#define		FRAME_CMD_LEN		0x04

static unsigned char *apk_data = NULL;


static int bl_apk_open(struct inode *inode, struct file *file)
{
	DEBUG();
	
	if(bl_ts == NULL){
		return -1;
	}
	apk_data = kzalloc(1024, GFP_KERNEL);
	if (apk_data == NULL) {	
		BL_PRINTF("can't allocate memory for apk\n");
		return -1;
	}
	return 0;
}

static int bl_apk_close(struct inode *inode, struct file *file)
{
	DEBUG();

	if (apk_data != NULL){
		kfree(apk_data);
	}
	return 0;
}

extern void bl_i2c_lock(int enable);
static int bl_apk_write(struct file *file, const char __user *buff, size_t count, loff_t *offp)
{

	int ret = 0;
	unsigned short len;

	DEBUG();
	
	if(copy_from_user(apk_data, buff, count)){
		return -EFAULT;
	}

	len = apk_data[2] + (apk_data[3]<<8);

	switch(apk_data[0]){

		case WRITE_CMD :{
			if(bl_ts->is_apk_debug == 1)
			{
				wait_event_interruptible(bl_ts->debug_queue, bl_ts->debug_sync_flag);
				bl_ts->debug_sync_flag = 0;
			}
			else{
				ret = bl_i2c_transfer(apk_data[1], &apk_data[FRAME_CMD_LEN], len,I2C_WRITE);
			}

			if(ret < 0){
				BL_PRINTF("___%s:i2c transfer error___\n",__func__);
				return -1;

			}
		}break;

		case WAKE_CMD :{
			if(apk_data[FRAME_CMD_LEN]){
				SET_WAKEUP_HIGH;
				SET_IRQ;
			}else{
				SET_WAKEUP_LOW;
			}

		}break;

		case INTERRUPT_CMD :{
			if(apk_data[FRAME_CMD_LEN]){
				BL_ENABLE_IRQ;
			}else{
				BL_DISABLE_IRQ;
			}
			
		}break;
		case I2C_LOCK_CMD :{
			BTL_DEBUG("bl_I2C_LOCK_CMD=%d\n",apk_data[FRAME_CMD_LEN]);
			if(apk_data[FRAME_CMD_LEN]){
				bl_i2c_lock(1);
			}else{
				bl_i2c_lock(0);
			}
		}break;	

		default :{
			return -1;
		}break;
	
	}
	
 	return count;
}

static int bl_apk_read(struct file *file, char __user *buff, size_t count, loff_t *offp)
{
	unsigned short len;
	int ret = 0;

	DEBUG();
	
	if(copy_from_user(apk_data,buff,FRAME_CMD_LEN)){
		return -EFAULT;
	}

	len = apk_data[2] + (apk_data[3]<<8);

	switch(apk_data[0]){

		case READ_CMD :{
			if(bl_ts->is_apk_debug == 1)
			{	
				bl_ts->debug_sync_flag = 0;
				BTL_DEBUG("___%s %d:i2c transfer \n",__func__,__LINE__);
				wait_event_interruptible(bl_ts->debug_queue, bl_ts->debug_sync_flag);
				
			}
			else{
				ret = bl_i2c_transfer(apk_data[1], apk_data, len,I2C_READ);
			}

			if(ret < 0){
				BTL_DEBUG("___%s %d:i2c transfer \n",__func__,__LINE__);
				return -1;
			}
		}break;

		case DRIVER_INFO :{
			apk_data[0] = 0x00;
		}break;

		default :{
			return -1;
		}break;
	
	}

	
	if(copy_to_user(buff,apk_data,len)){
		return -EFAULT; 
	}
		
	return count;
}

void apk_i2c_data_transfer(void)
{
	unsigned short len;
	int ret = 0;
	
	if(apk_data == NULL)
		return;
		
	len = apk_data[2] + (apk_data[3]<<8);
	BTL_DEBUG("\napk_i2c_data_transfer data[1]=%x len=%d\n\n",apk_data[1],len);
	
	bl_i2c_transfer(apk_data[1], apk_data, len,I2C_READ);
	if(ret < 0){
		BTL_DEBUG("___%s %d:i2c transfer error___\n",__func__,__LINE__);
		return;
	}
	BTL_DEBUG("___%s %d:apk_data[0]=%x apk_data[1]=%x \n",__func__,__LINE__,apk_data[0],apk_data[1]);
}

struct file_operations bl_apk_fops = {
	.owner	 = THIS_MODULE,
	.open    = bl_apk_open,
	.release = bl_apk_close,
	.write   = bl_apk_write,
	.read    = bl_apk_read,
};


#if 1

/************************config update by file node************************/
/************************************************************************
* Name: fts_GetFirmwareSize
* Brief:  get file size
* Input: file name
* Output: no
* Return: file size
***********************************************************************/
static int fts_GetFirmwareSize(char *firmware_name)
{
	struct file *pfile = NULL;
	struct inode *inode;
	//unsigned long magic;
	off_t fsize = 0;
	char filepath[128];
	memset(filepath, 0, sizeof(filepath)); 

	sprintf(filepath, "/sdcard/%s", firmware_name);

	if (NULL == pfile)
		pfile = filp_open(filepath, O_RDONLY, 0);
	if (IS_ERR(pfile)) 
	{
		pr_err("error occured while opening file %s.\n", filepath);
		return -EIO;
	}

	//inode = pfile->f_dentry->d_inode;
	inode = pfile->f_path.dentry->d_inode;
	//magic = inode->i_sb->s_magic;
	fsize = inode->i_size;
	filp_close(pfile, NULL);

	return fsize;
}

static int fts_ReadFirmware(char *firmware_name, unsigned char *firmware_buf)
{
	struct file *pfile = NULL;
	struct inode *inode;
	//unsigned long magic;
	off_t fsize;
	char filepath[128];
	loff_t pos;
	mm_segment_t old_fs;

	memset(filepath, 0, sizeof(filepath));
	sprintf(filepath, "/sdcard/%s", firmware_name);

	if (NULL == pfile)
		pfile = filp_open(filepath, O_RDONLY, 0);

	if (IS_ERR(pfile)) 
	{
		pr_err("error occured while opening file %s.\n", filepath);
		return -EIO;
	}

	inode = pfile->f_path.dentry->d_inode;
	//magic = inode->i_sb->s_magic;
	fsize = inode->i_size;

	old_fs = get_fs();
	set_fs(KERNEL_DS);

	pos = 0;
	vfs_read(pfile, firmware_buf, fsize, &pos);
	filp_close(pfile, NULL);
	set_fs(old_fs);

	return 0;
}

/************************************************************************
* Name: btl_fw_upgrade_with_app_file
* Brief:  upgrade with *.bin file
* Input: i2c info, file name
* Output: no
* Return: success =0
***********************************************************************/
int btl_fw_upgrade_with_app_file(struct i2c_client *client, char *firmware_name)
{
	u8 *pbt_buf = NULL;
	int i_ret = 1;
	int fwsize = fts_GetFirmwareSize(firmware_name);

	if (fwsize <= 0) 
	{
		dev_err(&client->dev, "%s ERROR:Get firmware size failed\n",__func__);
		return -EIO;
	}

	if (fwsize < 8 || fwsize > 54 * 1024) 
	{
		dev_dbg(&client->dev, "%s:FW length error\n", __func__);
		return -EIO;
	}

	/*=========FW upgrade========================*/
	pbt_buf = kmalloc(fwsize + 1, GFP_KERNEL);
	if(pbt_buf == NULL){
		dev_err(&client->dev, "%s ERROR:Get buf failed\n",__func__);
	}

	if (fts_ReadFirmware(firmware_name, pbt_buf)) 
	{
		dev_err(&client->dev, "%s() - ERROR: request_firmware failed\n",__func__);
		kfree(pbt_buf);
		return -EIO;
	}
	
	/*call the upgrade function */
	//i_ret = fts_ctpm_fw_upgrade(client, pbt_buf, fwsize);
	
	disable_irq_nosync(bl_ts->config_info.irq_number);

	bl_i2c_lock(1);
	i_ret = bl_update_flash(BIN_UPDATE,pbt_buf,fwsize);
	bl_i2c_lock(0);

	bl_ts_set_irq();
	enable_irq(bl_ts->config_info.irq_number);

	kfree(pbt_buf);

	return i_ret;
}
#endif

//TINNO DEGIN
//WJ ADD FOR FTM FORCE UPDATE
int bl_force_update_fw(void)
{
	int ret = 0;
	disable_irq_nosync(bl_ts->config_info.irq_number);
	bl_i2c_lock(1);
	ret = bl_force_update_flash(fwbin,sizeof(fwbin));
       if(ret<0)
          BL_PRINTF("===%s===fail!\n",__func__);
       else
          BL_PRINTF("===%s===success!\n",__func__);
	bl_i2c_lock(0);
	bl_ts_set_irq();
	enable_irq(bl_ts->config_info.irq_number);

	return ret;
}
//TINNO END

/**************************config init update fw************************************************/
#ifdef BL_AUTO_UPDATE_FARMWARE

int bl_update_fw(struct ts_info *ts)
{
	u8 fwverdata[2];
	//u8 dFactoryID;
	
	int ret = 0;
	int ret_FW = 0;
	fwverdata[0] = BL_FWVER_REG;
	
	//ret = bl_read_reg(bl_ts->driver.client, 0xb8, &ts->chip_info.chip_id);
	//ret = bl_read_reg(bl_ts->driver.client, 0xb5, &dFactoryID);
	
	bl_i2c_lock(1);
	ret_FW = bl_i2c_rxdata(bl_ts->driver.client, fwverdata, 2);
	bl_i2c_lock(0);
    BTL_DEBUG("btl geroge bl_update_fw: %d,fwbin = %d,ret_FW = %d\n", fwverdata[1],fwbin[BL_FWVER_ARGU_OFFSET],ret_FW);
	
	if(ret_FW < 0)
	{
		bl_i2c_lock(1);
		ret = bl_get_chip_id(&chip_id);
		bl_i2c_lock(0);
		printk("george ret = %d   chip_id = %d\n",ret,chip_id);
		if(ret < 0 || chip_id != BTL_FLASH_ID)
		{
			BTL_DEBUG("btl bl_update_fw error :chip_id = %d", chip_id);
			return -1;
		}
	}
	
	//if(fwbin[BL_CHIP_ID_OFFSET] == ts->chip_info.chip_id)
	//if(fwbin[BL_FACTORY_ID_OFFSET] == dFactoryID)
	//if(ret == 0) && (chip_id == BTL_FLASH_ID) && (fwverdata[1] != fwbin[BL_FWVER_ARGU_OFFSET]))
		
	if(((0 == ret_FW)&&(fwverdata[1] < fwbin[BL_FWVER_ARGU_OFFSET]))//i2c fw id
		||((ret_FW < 0)&&(0 == ret)&&(chip_id == BTL_FLASH_ID))) //nothing fw 
	{

		disable_irq(ts->config_info.irq_number);
		bl_i2c_lock(1);
		bl_update_flash(INIT_UPDATE,fwbin,sizeof(fwbin));
		bl_i2c_lock(0);
		bl_ts_set_irq();
		enable_irq(ts->config_info.irq_number);

	}

	return 0;
}
#endif
