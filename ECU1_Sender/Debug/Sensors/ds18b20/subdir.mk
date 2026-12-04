################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Sensors/ds18b20/ds18b20.c 

OBJS += \
./Sensors/ds18b20/ds18b20.o 

C_DEPS += \
./Sensors/ds18b20/ds18b20.d 


# Each subdirectory must supply rules for building sources it contributes
Sensors/ds18b20/%.o Sensors/ds18b20/%.su Sensors/ds18b20/%.cyclo: ../Sensors/ds18b20/%.c Sensors/ds18b20/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/App/Inc" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Comm" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Sensors/bmp280" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Sensors/ds18b20" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Sensors/speed" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Drivers_BSP" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Sensors-2f-ds18b20

clean-Sensors-2f-ds18b20:
	-$(RM) ./Sensors/ds18b20/ds18b20.cyclo ./Sensors/ds18b20/ds18b20.d ./Sensors/ds18b20/ds18b20.o ./Sensors/ds18b20/ds18b20.su

.PHONY: clean-Sensors-2f-ds18b20

