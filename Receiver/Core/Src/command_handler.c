/*
 * command_handler.c
 *
 * Created on: 2, November, 2026.
 * Author: Artyom Svetlichnyy
 */

#include "command_handler.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "queue.h"

#define MAXIMUM_COMMAND_LENGTH 5
#define PACKETS_IN_BUFFER 6
#define MESSAGES_IN_QUEUE 3	// Do not set to more than PACKETS_IN_BUFFER because that is a waste of memory in this implementation.
#define BUFFER_SIZE (MAXIMUM_COMMAND_LENGTH * PACKETS_IN_BUFFER)

typedef struct{
	uint16_t start_index;
	uint8_t packet_length;
} packet_message_t;

uint8_t buffer_Rx[MAXIMUM_COMMAND_LENGTH * PACKETS_IN_BUFFER];
QueueHandle_t message_queue = NULL;		// Has to be assigned within function scope.
volatile uint16_t previous_Size = 0;	// Used for calculating packet length in RxEventCallback.
UART_HandleTypeDef* huart_TTC;

// ToDo: For testing & debugging purposes only, so remove in final implementation:
// -----------------------------------------
UART_HandleTypeDef* huart_computer;
char buffer_Tx[36];
uint8_t known_packets[][MAXIMUM_COMMAND_LENGTH] = {
		{3, 6, 36},
		{1, 2, 3},
		{3, 6, 9}
};
uint8_t error_flag = 0;
// -----------------------------------------

void begin_command_handle(UART_HandleTypeDef* huart_TTC_in){
	message_queue = xQueueCreate(MESSAGES_IN_QUEUE, sizeof(packet_message_t));
	huart_TTC = huart_TTC_in;
	HAL_UARTEx_ReceiveToIdle_DMA(huart_TTC, buffer_Rx, MAXIMUM_COMMAND_LENGTH);
	__HAL_DMA_DISABLE_IT(huart_TTC -> hdmarx, DMA_IT_HT);
	__HAL_DMA_DISABLE_IT(huart_TTC -> hdmarx, DMA_IT_TC);
}

void begin_command_handle_TEST(UART_HandleTypeDef* huart_TTC_in, UART_HandleTypeDef* huart_computer_in){
	message_queue = xQueueCreate(MESSAGES_IN_QUEUE, sizeof(packet_message_t));
	huart_TTC = huart_TTC_in;
	huart_computer = huart_computer_in;

	HAL_StatusTypeDef huart_TTC_status = HAL_UARTEx_ReceiveToIdle_DMA(huart_TTC, buffer_Rx, BUFFER_SIZE);
	__HAL_DMA_DISABLE_IT(huart_TTC -> hdmarx, DMA_IT_HT);
	__HAL_DMA_DISABLE_IT(huart_TTC -> hdmarx, DMA_IT_TC);
	if (huart_TTC_status != HAL_OK){
		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
		if (HAL_UART_Transmit(huart_computer, (uint8_t*) "Could not set up initial receive.",
				sizeof("Could not set up initial receive.") / sizeof(uint8_t), portMAX_DELAY) != HAL_OK){
			HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
			HAL_Delay(500);
			HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
			HAL_Delay(500);
			HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
			HAL_Delay(500);
			HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
			HAL_Delay(36000);
		}
	}
}

/*
 * Simple form of packet interpretation.
 * Will later be replaced with void interpret_packet().
 */
static bool packet_in_known_packets(const uint8_t* packet, const uint8_t known_packets[][MAXIMUM_COMMAND_LENGTH],
								uint8_t number_of_rows_in_known_packets){
	for (uint8_t i = 0; i < number_of_rows_in_known_packets; i++){
		if (packet[0] == known_packets[i][0] && packet[1] == known_packets[i][1] && packet[2] == known_packets[i][2]){
			return (true);
		}
	}

	return (false);
}

/*
 * @brief: Checks whether the packet is complete and acts upon it.
 * @param: The array which holds the contents of the packet.
 * @return: Whether the packet is complete.
 */
/* static bool verify_and_interpret_packet(const uint8_t* packet, uint8_t calculated_length_of_packet){
	// 1) Check that the length of the packet matches the calculated_length, otherwise return false:
	if (packet[...] == calculated_length_of_packet){
		// 2) Determine the opcode of the packet.
		uint8_t opcode = packet[...];

		// 3) Make a switch statement of all actions that depend on the opcode.
		switch(opcode){
			case (...):
				break;
		}
	}

	return (false);
} */

void command_handle(void){
	packet_message_t incoming_message;
	uint8_t packet_from_message[MAXIMUM_COMMAND_LENGTH];

	xQueueReceive(message_queue, &incoming_message, portMAX_DELAY);
	if (incoming_message.start_index + incoming_message.packet_length > BUFFER_SIZE){
		// Wrap around (modulo appending).
		uint8_t first_section = BUFFER_SIZE - 1 * incoming_message.start_index;
		uint8_t second_section = incoming_message.packet_length - 1 * first_section;

		memcpy(packet_from_message, &buffer_Rx[incoming_message.start_index], first_section);
		memcpy(&packet_from_message[first_section], buffer_Rx, second_section);
	}
	else{
		// Linear appending.
		memcpy(packet_from_message, &buffer_Rx[incoming_message.start_index], incoming_message.packet_length);
	}

	// ToDo: Call the packet verification and interpretation here.
}

void command_handle_TEST(void){
	packet_message_t incoming_message;
	uint8_t packet_from_message[MAXIMUM_COMMAND_LENGTH];

	xQueueReceive(message_queue, &incoming_message, portMAX_DELAY);
	if (incoming_message.start_index + incoming_message.packet_length > BUFFER_SIZE){
		// Wrap around (modulo) appending.
		uint8_t first_section = BUFFER_SIZE - 1 * incoming_message.start_index;
		uint8_t second_section = incoming_message.packet_length - 1 * first_section;

		memcpy(packet_from_message, &buffer_Rx[incoming_message.start_index], first_section);
		memcpy(&packet_from_message[first_section], buffer_Rx, second_section);
	}
	else{
		// Linear appending.
		memcpy(packet_from_message, &buffer_Rx[incoming_message.start_index], incoming_message.packet_length);
	}

	if (packet_in_known_packets(packet_from_message, known_packets, 3) == true){
		uint8_t length_of_Tx_message = snprintf(buffer_Tx, sizeof(buffer_Tx), "%u %u %u\n",
										packet_from_message[0], packet_from_message[1], packet_from_message[2]);
		HAL_UART_Transmit(huart_computer, (uint8_t*) buffer_Tx, length_of_Tx_message, portMAX_DELAY);

		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
		HAL_Delay(100);
		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
	}
	else if (error_flag == 0){
		error_flag = 1;
		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
	}
}

/*
 * @brief: User implementation of HAL UART receive event call back.
 * @note: Refer to the declaration of the function within HAL drivers.
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size){
	if (huart -> Instance == huart_TTC -> Instance){
		if (HAL_UARTEx_GetRxEventType(huart) == HAL_UART_RXEVENT_IDLE){
			uint8_t calculated_packet_length = 0;

			if (Size > previous_Size){
				// This is linear appending.
				calculated_packet_length = Size - 1 * previous_Size;
			}
			else if (Size < previous_Size){
				// This is wrap around (modulo) appending.
				calculated_packet_length = BUFFER_SIZE - 1 * previous_Size + Size;
			}
			else{
				return;
			}

			packet_message_t new_packet_message = {
					.start_index = previous_Size,
					.packet_length = calculated_packet_length
			};
			previous_Size = Size % BUFFER_SIZE;
			BaseType_t xHigherPriorityTaskWoken = pdFALSE;
			xQueueSendFromISR(message_queue, &new_packet_message, &xHigherPriorityTaskWoken);
			portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
		}
	}
}

/*
 * @brief: User implementation of HAL UART error callback.
 * @note: Refer to the declaration of the function within HAL drivers.
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart){
	// ToDo: Implement the UART error handling.
	if (huart -> Instance == huart_TTC -> Instance){
		uint32_t error = HAL_UART_GetError(huart);

		// 1) Clear any potential error flags:
		__HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_PEF | UART_CLEAR_FEF | UART_CLEAR_NEF | UART_CLEAR_OREF);

		// 2) Clears the contents of the RDR register:
		//__HAL_UART_FLUSH_DRREGISTER(huart);	Unsure how this works!

		// 3) Reset the Rx buffer tracking:
		previous_Size = 0;

		// 4) Restart the DMA reception:
		HAL_UARTEx_ReceiveToIdle_DMA(huart_TTC, buffer_Rx, BUFFER_SIZE);
		__HAL_DMA_DISABLE_IT(huart_TTC -> hdmarx, DMA_IT_HT);
		__HAL_DMA_DISABLE_IT(huart_TTC -> hdmarx, DMA_IT_TC);

		// 5) ToDo: Log the error code.
	}
}



