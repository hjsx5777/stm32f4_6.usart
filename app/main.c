#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "stm32f4xx.h"

static void board_lowlevel_init(void) // GPIO和USART的时钟使能函数
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1ENR_GPIOAEN, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2ENR_USART1EN, ENABLE);
}

static void usart_init(void) // USART1的初始化函数，设置波特率，数据位，停止位，校验位等参数，并且把GPIOA的9和10引脚设置为复用功能，复用为USART1的功能
{
	USART_InitTypeDef USART_InitStructure;
	USART_StructInit(&USART_InitStructure);

	USART_InitStructure.USART_BaudRate = 115200u;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_Init(USART1, &USART_InitStructure);

	GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_StructInit(&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	USART_Init(USART1, &USART_InitStructure);
	USART_Cmd(USART1, ENABLE);
}

int main(void)
{

	board_lowlevel_init();
	usart_init();

	printf("hello world\r\n"); // 重定向的输出函数
	printf("%s %d %f\r\n", "hello", 123, 234.456f);
	puts("puts");
	// puts和printf的区别：putstring（puts）只能打印字符串，没法打印其他类型的数据，而且会自动加换行

	while (1)
	{
		// USART_ClearFlag(USART1, USART_FLAG_RXNE);  这行有点多余，因为下面读信息赋给rdata的时候会自动把rxne清空
		while (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == RESET)
			;
		// 死等数据进入，rxne接收后状态为1才能跳出while继续向下执行。
		uint8_t rdata = (uint8_t)USART_ReceiveData(USART1); // 读取接收到的数据，USART_ReceiveData函数会从USART1的接收数据寄存器中读取数据，并且自动清除RXNE标志，表示数据已经被读取，可以继续接收下一个数据。
		printf("received:%c ascii:%d\r\n", rdata, rdata);	// 打印接收到的数据，%c格式说明符用来打印字符，%d格式说明符用来打印整数，这里我们把接收到的数据既当作字符打印出来，也当作整数打印出来，这样就可以看到它的ASCII码值。
	}
}

/*
重定向了printf函数执行到最后时调用的fputc函数，fputc原本是用来把输出指向屏幕或者无指向，使用重定向后覆盖了原来的指向而去指向串口，所以直接调用printf和puts就可以输出到串口
*/
int fputc(int c, FILE *stream) // 这里的c是printf函数传入的字符，stream是一个文件流指针，通常指向标准输出(stdout)，但在这里我们并不使用它，因为我们要把输出重定向到USART1，所以直接忽略这个参数。
{

	(void)stream; // 这个参数在这里没有被使用，所以用(void)stream来避免编译器的警告，表示我们故意不使用这个参数。

	USART_ClearFlag(USART1, USART_FLAG_TC); // 清除发送完成标志位
	USART_SendData(USART1, (uint16_t)c);	// 发送一个字符到USART1，c是要发送的字符，强制转换为uint16_t类型，因为USART_SendData函数需要一个16位的数据参数。
	while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET)
		; // 等待发送完成，当TC标志被置位时，表示数据已经发送完成，可以继续发送下一个字符。

	return c; // 返回发送的字符，这样printf函数就可以继续处理下一个字符，直到整个字符串都被发送完毕。
}

/*未被使用的串口发送函数*/
/*
static void usart_write(const char str[])// 这个函数用来发送字符串到USART1，参数str是要发送的字符串数组，函数内部会循环发送字符串中的每个字符，直到遇到字符串末尾的空字符'\0'为止。
{
	int len = strlen(str); // 计算字符串长度，strlen函数会返回字符串的长度，不包括字符串末尾的空字符'\0'，所以len是字符串中实际字符的数量。
	for (int i = 0; i < len; i++)
	{
		USART_ClearFlag(USART1, USART_FLAG_TC);	  // 发送数据前先清除TC标志，TC标志表示传输完成，当发送数据后，TC标志会被置位，表示数据已经发送完成。清除TC标志是为了确保在发送下一个字符之前，之前的字符已经完全发送出去。
		USART_SendData(USART1, (uint16_t)str[i]); // 发送字符串中的每个字符，USART_SendData函数会将数据发送到USART1的发送数据寄存器中，等待发送完成。
		while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET)
			; // 等待TC标志被置位，表示数据已经发送完成。这个循环会一直等待，直到TC标志被置位，确保每个字符都被正确发送出去。
	}
}
*/