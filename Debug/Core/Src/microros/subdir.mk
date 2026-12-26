################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/microros/custom_memory_manager.c \
../Core/Src/microros/microros_allocators.c \
../Core/Src/microros/microros_time.c \
../Core/Src/microros/udp_transport.c 

OBJS += \
./Core/Src/microros/custom_memory_manager.o \
./Core/Src/microros/microros_allocators.o \
./Core/Src/microros/microros_time.o \
./Core/Src/microros/udp_transport.o 

C_DEPS += \
./Core/Src/microros/custom_memory_manager.d \
./Core/Src/microros/microros_allocators.d \
./Core/Src/microros/microros_time.d \
./Core/Src/microros/udp_transport.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/microros/%.o Core/Src/microros/%.su Core/Src/microros/%.cyclo: ../Core/Src/microros/%.c Core/Src/microros/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F407xx -c -I../Core/Inc -I"C:/Users/PCB/STM32CubeIDE/workspace_microros/eth_lwip/Middlewares/micro_ros/include" -I../LWIP/App -I../LWIP/Target -I../Middlewares/Third_Party/LwIP/src/include -I../Middlewares/Third_Party/LwIP/system -I../Drivers/STM32F4xx_HAL_Driver/Inc -I../Drivers/STM32F4xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2 -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Drivers/BSP/Components/dp83848 -I../Middlewares/Third_Party/LwIP/src/include/netif/ppp -I../Drivers/CMSIS/Device/ST/STM32F4xx/Include -I../Middlewares/Third_Party/LwIP/src/include/lwip -I../Middlewares/Third_Party/LwIP/src/include/lwip/apps -I../Middlewares/Third_Party/LwIP/src/include/lwip/priv -I../Middlewares/Third_Party/LwIP/src/include/lwip/prot -I../Middlewares/Third_Party/LwIP/src/include/netif -I../Middlewares/Third_Party/LwIP/src/include/compat/posix -I../Middlewares/Third_Party/LwIP/src/include/compat/posix/arpa -I../Middlewares/Third_Party/LwIP/src/include/compat/posix/net -I../Middlewares/Third_Party/LwIP/src/include/compat/posix/sys -I../Middlewares/Third_Party/LwIP/src/include/compat/stdc -I../Middlewares/Third_Party/LwIP/system/arch -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src-2f-microros

clean-Core-2f-Src-2f-microros:
	-$(RM) ./Core/Src/microros/custom_memory_manager.cyclo ./Core/Src/microros/custom_memory_manager.d ./Core/Src/microros/custom_memory_manager.o ./Core/Src/microros/custom_memory_manager.su ./Core/Src/microros/microros_allocators.cyclo ./Core/Src/microros/microros_allocators.d ./Core/Src/microros/microros_allocators.o ./Core/Src/microros/microros_allocators.su ./Core/Src/microros/microros_time.cyclo ./Core/Src/microros/microros_time.d ./Core/Src/microros/microros_time.o ./Core/Src/microros/microros_time.su ./Core/Src/microros/udp_transport.cyclo ./Core/Src/microros/udp_transport.d ./Core/Src/microros/udp_transport.o ./Core/Src/microros/udp_transport.su

.PHONY: clean-Core-2f-Src-2f-microros

