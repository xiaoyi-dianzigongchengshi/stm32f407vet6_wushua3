#include "uart_app.h"

//void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
//{
//	if(huart->Instance == USART1)
//    {
//        uart_rx_time = uwTick;
//        uart_rx_index++;
//        HAL_UART_Receive_IT(&huart1,&uart_rx_buff[uart_rx_index],1);
//    }
//	if(huart->Instance == UART5)
//	{
//			uart_rx_time = uwTick;
//			uart_rx_index++;
//			HAL_UART_Receive_IT(&huart5,&uart5_rx_buff[uart_rx_index],1);
//	}
//}

//void uart_proc(void)
//{
//    if(uart_rx_index == 0)
//    {
//        return;
//    }
//    if(uwTick - uart_rx_time >= 100)
//    {

//        memset(uart_rx_buff,0,uart_rx_index);
//        uart_rx_index = 0;
//        huart1.pRxBuffPtr= uart_rx_buff;
//    }
//}

typedef struct {
    UART_HandleTypeDef *huart;
    uint8_t *rx_buffer;
    uint16_t rx_index;
    uint32_t last_rx_time;
    uint16_t buffer_size;
} uart_device_t;

// 为每个串口创建实例
uart_device_t uart1_dev = {
    .huart = &huart1,
    .rx_buffer = uart_rx_buff,
    .buffer_size = sizeof(uart_rx_buff)
};

uart_device_t uart5_dev = {
    .huart = &huart5,
    .rx_buffer = uart5_rx_buff,
    .buffer_size = sizeof(uart5_rx_buff)
};

void uart_init(void)
{
	HAL_UART_Receive_IT(&huart1,uart_rx_buff,1);
	HAL_UART_Receive_IT(&huart5,uart5_rx_buff,1);
}

// 通用接收完成回调
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    uart_device_t *dev = NULL;
    
    if(huart->Instance == USART1) {
        dev = &uart1_dev;
    } 
    else if(huart->Instance == UART5) {
        dev = &uart5_dev;
    }
    
    if(dev != NULL) {
        dev->last_rx_time = uwTick;
        
        // 检查缓冲区边界
        if(dev->rx_index < dev->buffer_size - 1) { // 保留一个字节用于NULL终止符
            dev->rx_index++;
            HAL_UART_Receive_IT(dev->huart, &dev->rx_buffer[dev->rx_index], 1);
        } else {
            // 缓冲区溢出处理 - 重置索引并重新开始
            dev->rx_index = 0;
            HAL_UART_Receive_IT(dev->huart, dev->rx_buffer, 1);
        }
    }
}

/**********************************************************
// 为每个串口单独的数据处理函数
void uart1_data_process(uint8_t *data, uint16_t length)
{
    // 在这里实现USART1的数据解析逻辑
    // 例如: 解析MODBUS, NMEA或其他协议
}

void uart5_data_process(uint8_t *data, uint16_t length)
{
    // 在这里实现UART5的数据解析逻辑
    // 例如: 解析自定义协议或传感器数据
}
**********************************************************/


// 解析 JSON 数据的函数
//void parse_json_data(char *json_str)
//{
//    // 查找 "led_sw" 键
//    char *led_sw_key = strstr(json_str, "\"led_sw\"");
//    if (led_sw_key == NULL) {
////        my_printf(&huart1, "led_sw key not found\r\n");
//        return;
//    }
//    
//    // 查找冒号分隔符
//    char *colon = strchr(led_sw_key, ':');
//    if (colon == NULL) {
////        my_printf(&huart1, "Colon not found after led_sw\r\n");
//        return;
//    }
//    
//    // 查找值
//    char *value_start = colon + 1;
//    
//    // 跳过可能的空格
//    while (*value_start == ' ' || *value_start == '\t') {
//        value_start++;
//    }
//    
//    // 检查值是否为 true
//    if (strncmp(value_start, "true", 4) == 0) {
////        my_printf(&huart1, "led_sw is true\r\n");
//        // 在这里添加处理 true 情况的代码
//			value2++;
//    } 
//    // 检查值是否为 false
//    else if (strncmp(value_start, "false", 5) == 0) {
////        my_printf(&huart1, "led_sw is false\r\n");
//			value2--;
//        // 在这里添加处理 false 情况的代码
//    } 
//    else {
//        //my_printf(&huart1, "Unknown value for led_sw: %s\r\n", value_start);
//    }
//}


// 解析 JSON 数据的函数
void parse_json_data(char *json_str)
{
    // 查找 "led_sw" 键
    char *led_sw_key = strstr(json_str, "\"led_sw\"");
    if (led_sw_key != NULL) {
        // 查找冒号分隔符
        char *colon = strchr(led_sw_key, ':');
        if (colon != NULL) {
            // 查找值
            char *value_start = colon + 1;
            
            // 跳过可能的空格
            while (*value_start == ' ' || *value_start == '\t') {
                value_start++;
            }
            
            // 检查值是否为 true
            if (strncmp(value_start, "true", 4) == 0) {
                value2++;
            } 
            // 检查值是否为 false
            else if (strncmp(value_start, "false", 5) == 0) {
                value2--;
            }
        }
    }
    
    // 查找 "wendu_zhi1" 键
    char *wendu_key = strstr(json_str, "\"wendu_zhi1\"");
    if (wendu_key != NULL) {
        // 查找冒号分隔符
        char *colon = strchr(wendu_key, ':');
        if (colon != NULL) {
            // 查找值
            char *value_start = colon + 1;
            
            // 跳过可能的空格
            while (*value_start == ' ' || *value_start == '\t') {
                value_start++;
            }
            
            // 提取数值
            value2 = atoi(value_start); // 将字符串转换为整数
            // 如果需要浮点数，可以使用: float wendu_value = atof(value_start);
            
            // 在这里可以使用获取到的温度值
            // 例如: my_printf(&huart1, "温度值: %d\r\n", wendu_value);
            
            // 或者存储到全局变量中供其他地方使用
            // global_temperature = wendu_value;
        }
    }
}


// 修改 uart5_data_handler 函数
void uart5_data_handler(uint8_t *data, uint16_t length)
{
    // 查找 JSON 数据的起始位置
    char *json_start = strchr((char *)data, '{');
    if (json_start == NULL) {
        //my_printf(&huart1, "No JSON data found\r\n");
        return;
    }
    
    // 查找 JSON 数据的结束位置
    char *json_end = strrchr((char *)data, '}');
    if (json_end == NULL) {
        //my_printf(&huart1, "Incomplete JSON data\r\n");
        return;
    }
    
    // 计算 JSON 数据长度
    int json_length = json_end - json_start + 1;
    
    // 分配内存并复制 JSON 数据
    char *json_str = (char *)malloc(json_length + 1);
    if (json_str == NULL) {
        //my_printf(&huart1, "Memory allocation failed\r\n");
        return;
    }
    
    strncpy(json_str, json_start, json_length);
    json_str[json_length] = '\0'; // 确保字符串以 NULL 结尾
    
    //my_printf(&huart1, "Extracted JSON: %s\r\n", json_str);
    
    // 解析 JSON 数据
    parse_json_data(json_str);
    
    // 释放内存
    free(json_str);
}





// 统一的数据处理任务
void uart_proc(void)
{
    // 处理USART1数据
    if(uart1_dev.rx_index > 0 && (uwTick - uart1_dev.last_rx_time >= 100)) {
				
        //uart1_data_process(uart1_dev.rx_buffer, uart1_dev.rx_index);
        memset(uart1_dev.rx_buffer, 0, uart1_dev.buffer_size);
        uart1_dev.rx_index = 0;
        uart1_dev.huart->pRxBuffPtr = uart1_dev.rx_buffer;
    }
    
    // 处理UART5数据
    if(uart5_dev.rx_index > 0 && (uwTick - uart5_dev.last_rx_time >= 100)) {
        // 添加NULL终止符
        uart5_dev.rx_buffer[uart5_dev.rx_index] = '\0';
        
        // 打印接收到的数据
				uart5_data_handler(uart5_dev.rx_buffer, uart5_dev.rx_index);
        
        // 清空整个缓冲区，而不仅仅是已接收的部分
        memset(uart5_dev.rx_buffer, 0, uart5_dev.buffer_size);
        uart5_dev.rx_index = 0;
        uart5_dev.huart->pRxBuffPtr = uart5_dev.rx_buffer;
    }
}
