################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Sensors/bmp280/bmp280.c 

OBJS += \
./Sensors/bmp280/bmp280.o 

C_DEPS += \
./Sensors/bmp280/bmp280.d 


# Each subdirectory must supply rules for building sources it contributes
Sensors/bmp280/%.o Sensors/bmp280/%.su Sensors/bmp280/%.cyclo: ../Sensors/bmp280/%.c Sensors/bmp280/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/App/Inc" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Comm" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Sensors/bmp280" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Sensors/ds18b20" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Sensors/speed" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/b1/Drivers_BSP" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Sensors-2f-bmp280

clean-Sensors-2f-bmp280:
	-$(RM) ./Sensors/bmp280/bmp280.cyclo ./Sensors/bmp280/bmp280.d ./Sensors/bmp280/bmp280.o ./Sensors/bmp280/bmp280.su

.PHONY: clean-Sensors-2f-bmp280

