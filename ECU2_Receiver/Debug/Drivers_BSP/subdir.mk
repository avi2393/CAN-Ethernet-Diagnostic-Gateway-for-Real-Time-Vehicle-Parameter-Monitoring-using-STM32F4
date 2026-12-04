################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers_BSP/debug_uart.c 

OBJS += \
./Drivers_BSP/debug_uart.o 

C_DEPS += \
./Drivers_BSP/debug_uart.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers_BSP/%.o Drivers_BSP/%.su Drivers_BSP/%.cyclo: ../Drivers_BSP/%.c Drivers_BSP/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/App/Inc" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Comm" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Data" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Network" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Drivers_BSP" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Network/ioLibrary" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers_BSP

clean-Drivers_BSP:
	-$(RM) ./Drivers_BSP/debug_uart.cyclo ./Drivers_BSP/debug_uart.d ./Drivers_BSP/debug_uart.o ./Drivers_BSP/debug_uart.su

.PHONY: clean-Drivers_BSP

