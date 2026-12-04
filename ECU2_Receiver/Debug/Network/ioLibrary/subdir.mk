################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Network/ioLibrary/socket.c \
../Network/ioLibrary/w5500.c \
../Network/ioLibrary/wizchip_conf.c 

OBJS += \
./Network/ioLibrary/socket.o \
./Network/ioLibrary/w5500.o \
./Network/ioLibrary/wizchip_conf.o 

C_DEPS += \
./Network/ioLibrary/socket.d \
./Network/ioLibrary/w5500.d \
./Network/ioLibrary/wizchip_conf.d 


# Each subdirectory must supply rules for building sources it contributes
Network/ioLibrary/%.o Network/ioLibrary/%.su Network/ioLibrary/%.cyclo: ../Network/ioLibrary/%.c Network/ioLibrary/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F446xx -c -I../Core/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Drivers/CMSIS/Include -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/App/Inc" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Comm" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Data" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Network" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Drivers_BSP" -I"C:/Users/Avishkar/OneDrive/Desktop/Major_project/receiver446re/Network/ioLibrary" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Network-2f-ioLibrary

clean-Network-2f-ioLibrary:
	-$(RM) ./Network/ioLibrary/socket.cyclo ./Network/ioLibrary/socket.d ./Network/ioLibrary/socket.o ./Network/ioLibrary/socket.su ./Network/ioLibrary/w5500.cyclo ./Network/ioLibrary/w5500.d ./Network/ioLibrary/w5500.o ./Network/ioLibrary/w5500.su ./Network/ioLibrary/wizchip_conf.cyclo ./Network/ioLibrary/wizchip_conf.d ./Network/ioLibrary/wizchip_conf.o ./Network/ioLibrary/wizchip_conf.su

.PHONY: clean-Network-2f-ioLibrary

