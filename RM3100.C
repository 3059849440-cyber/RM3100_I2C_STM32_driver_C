#include "RM3100.h"
//Author:dd 2026/2/11
uint8_t RM3100ReadID(void){
	uint8_t data=0;
	uint8_t addr_hshake=ADDR_HSHAKE;
//	HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&RM3100_I2C,RM3100_ADDRESS,ADDR_HSHAKE,I2C_MEMADD_SIZE_8BIT,&data, 1, 1000);
	
	HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&RM3100_I2C,RM3100_ADDRESS,&addr_hshake,1,1000); //addr_hshake要写成目标寄存器地址
	status = HAL_I2C_Master_Receive(&RM3100_I2C,(RM3100_ADDRESS|1),&data,1,1000);
	
	//两种写法都可以，读取0x35寄存器值，并与1b进行比较
	if(status!=HAL_OK){
//		printf("RM3100 I2C Error!\r\n");
		return 1;
	}
	else{
		if(data!=0x1B){
//			printf("RM3100 detected Error! %x\r\n",data);
			return 1;
		}
		else{
//			printf("RM3100 Address = %x\r\n",data);
			return 0;
		}
	}
}

uint8_t RM3100_Init(void){
	uint8_t CCR[6] = {0, 200, 0, 200, 0, 200};
	if(RM3100ReadID()) {return 1;}
	else{
		HAL_StatusTypeDef status = HAL_I2C_Mem_Write(&RM3100_I2C,RM3100_ADDRESS,ADDR_CCX,I2C_MEMADD_SIZE_8BIT,CCR, 6, 1000);
		
		//发送一次poll请求，开始测量
		uint8_t data=POLL_XYZ;
		HAL_StatusTypeDef status1 = HAL_I2C_Mem_Write(&RM3100_I2C,RM3100_ADDRESS,ADDR_POLL,I2C_MEMADD_SIZE_8BIT,&data, 1, 1000);
		
		if(status!=HAL_OK | status1!=HAL_OK){
//			printf("Error!,status=%d,status1=%d\r\n",status,status1);
			return 1;
		}
		else{
			return 0;
		}		
	}
}

uint8_t RM3100_CheckDataReady(void)
{
	uint8_t cResult;
	HAL_I2C_Mem_Read(&RM3100_I2C,RM3100_ADDRESS,ADDR_STATUS,I2C_MEMADD_SIZE_8BIT,&cResult,1,1000);
	cResult = cResult&0x80;
//	printf("%x\r\n",cResult);
	return cResult; 
}

uint8_t RM3100_GetData(short *x,short *y,short*z){
	static long Mag_Data[3] = {0};
	uint8_t temp[9]={0};
	uint8_t poll_request=POLL_XYZ;
	if(RM3100_CheckDataReady()==0x80){//data ready
		
		//读取9个字节
		HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&RM3100_I2C,RM3100_ADDRESS,ADDR_MX,I2C_MEMADD_SIZE_8BIT,temp, 9, 1000);
		Mag_Data[0]= (long)temp[0]<<16 | (long)temp[1]<<8 | temp[2];
		
		if(Mag_Data[0] >= 0x00800000) {Mag_Data[0] |= 0xff000000;}
		Mag_Data[1] = (long)temp[3]<<16 | (long)temp[4]<<8 | temp[5];
		
		if(Mag_Data[1] >= 0x00800000) {Mag_Data[1] |= 0xff000000;}
		Mag_Data[2] = (long)temp[6]<<16 | (long)temp[7]<<8 | temp[8];
		
		if(Mag_Data[2] >= 0x00800000) {Mag_Data[2] |= 0xff000000;}
		
		*x = Mag_Data[0];
		*y = Mag_Data[1];
		*z = Mag_Data[2];
		
		//发送一次poll请求，开始测量
		HAL_StatusTypeDef status1 = HAL_I2C_Mem_Write(&RM3100_I2C,RM3100_ADDRESS,ADDR_POLL,I2C_MEMADD_SIZE_8BIT,&poll_request, 1, 1000);
		if(status!=HAL_OK | status1!=HAL_OK){
//			printf("Error!,status=%d,status1=%d\r\n",status,status1);
			return 1;
		}
		else{
			return 0;
		}
	}
	else{
//		printf("Data Not Ready!\r\n");
		return 1;
	}
}
// 连续模式初始化
uint8_t RM3100_Init_Continuous(void){
    uint8_t CCR[6] = {0, 200, 0, 200, 0, 200};  // Cycle Count = 200
    
    if(RM3100ReadID()) {
        return 1;
    }
    
    // 配置Cycle Count寄存器
    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(&RM3100_I2C, RM3100_ADDRESS, 
                                                  ADDR_CCX, I2C_MEMADD_SIZE_8BIT, 
                                                  CCR, 6, 1000);
    
    // 配置TMRC寄存器 (更新速率)
    uint8_t tmrc = TMRC_DEFAULT;  // 0x94 对应约100Hz
    HAL_StatusTypeDef status1 = HAL_I2C_Mem_Write(&RM3100_I2C, RM3100_ADDRESS, 
                                                    ADDR_TMRC, I2C_MEMADD_SIZE_8BIT, 
                                                    &tmrc, 1, 1000);
    
    // 启动连续测量模式 (CMM寄存器)
    uint8_t cmm = 0x79;  // 0x79 = 0111 1001: XYZ轴连续测量 + DRdy使能 + 启动
    HAL_StatusTypeDef status2 = HAL_I2C_Mem_Write(&RM3100_I2C, RM3100_ADDRESS, 
                                                    ADDR_CMM, I2C_MEMADD_SIZE_8BIT, 
                                                    &cmm, 1, 1000);
    
    if(status != HAL_OK || status1 != HAL_OK || status2 != HAL_OK){
        return 1;
    }
    
    return 0;
}

// 连续模式读取数据
uint8_t RM3100_GetData_Continuous(short *x, short *y, short *z){
    static long Mag_Data[3] = {0};
    uint8_t temp[9] = {0};
    
    // 检查数据是否准备好
    if(RM3100_CheckDataReady() == 0x80){
        // 读取9个字节的磁场数据
        HAL_StatusTypeDef status = HAL_I2C_Mem_Read(&RM3100_I2C, RM3100_ADDRESS, 
                                                      ADDR_MX, I2C_MEMADD_SIZE_8BIT, 
                                                      temp, 9, 1000);
        
        // 解析X轴数据 (24位有符号数)
        Mag_Data[0] = (long)temp[0]<<16 | (long)temp[1]<<8 | temp[2];
        if(Mag_Data[0] >= 0x00800000) {
            Mag_Data[0] |= 0xFF000000;  // 符号扩展
        }
        
        // 解析Y轴数据
        Mag_Data[1] = (long)temp[3]<<16 | (long)temp[4]<<8 | temp[5];
        if(Mag_Data[1] >= 0x00800000) {
            Mag_Data[1] |= 0xFF000000;
        }
        
        // 解析Z轴数据
        Mag_Data[2] = (long)temp[6]<<16 | (long)temp[7]<<8 | temp[8];
        if(Mag_Data[2] >= 0x00800000) {
            Mag_Data[2] |= 0xFF000000;
        }
        
        // 根据你的坐标系调整
        *x = Mag_Data[0];
        *y = Mag_Data[1];
        *z = Mag_Data[2];
        
        if(status != HAL_OK){
            return 1;
        }
        
        return 0;
    }
    else{
        return 1;  // 数据未准备好
    }
}

// 停止连续模式
uint8_t RM3100_Stop_Continuous(void){
    uint8_t cmm = 0x00;  // 停止连续测量
    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(&RM3100_I2C, RM3100_ADDRESS, 
                                                  ADDR_CMM, I2C_MEMADD_SIZE_8BIT, 
                                                  &cmm, 1, 1000);
    
    return (status == HAL_OK) ? 0 : 1;
}
