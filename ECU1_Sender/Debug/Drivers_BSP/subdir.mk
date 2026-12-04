################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Drivers_BSP/delay_us.c 

OBJS += \
./Drivers_BSP/delay_us.o 

C_DEPS += \
./Drivers_BSP/delay_us.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers_BSP/%.o Drivers_BSP/%.su Drivers_BSP/%.cyclo: ../Drivers_BSP/%.c Drivers_BSP/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/App/Inc" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Comm" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Sensors/bmp280" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Sensors/ds18b20" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Sensors/speed" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Drivers_BSP" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Drivers_BSP

clean-Drivers_BSP:
	-$(RM) ./Drivers_BSP/delay_us.cyclo ./Drivers_BSP/delay_us.d ./Drivers_BSP/delay_us.o ./Drivers_BSP/delay_us.su

.PHONY: clean-Drivers_BSP

