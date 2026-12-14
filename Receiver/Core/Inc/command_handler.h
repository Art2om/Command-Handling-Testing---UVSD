/*
 * command_handler.h
 *
 * Created on: 2, November, 2026
 * Author: Artyom Svetlichnyy
 */

#ifndef INC_COMMAND_HANDLER_H_
#define INC_COMMAND_HANDLER_H_

// SIMPLIFICATION: All commands have an idle pause in between.
// CURRENT QUESTION: What happens if the command processing task gets blocked by higher priority tasks?

#include "stm32h7xx_hal.h"

/*
 * @brief: Sets the UART peripheral to listen for commands, serving as an abstraction layer.
 * @param: UART peripheral handle to begin listening for commands.
 */
void begin_command_handle(UART_HandleTypeDef* huart_TTC);
void begin_command_handle_TEST(UART_HandleTypeDef* huart_TTC_in, UART_HandleTypeDef* huart_computer_in);

/*
 * @brief: The command parsing and interpretation function.
 */
void command_handle(void);
void command_handle_TEST(void);

#endif /* INC_COMMAND_HANDLER_H_ */
