# STM32F407 + micro-ROS Jazzy

Проект интеграции STM32F407 с ROS 2 через Ethernet. Микроконтроллер публикует данные, которые доступны в ROS 2 и визуализируются в Foxglove Studio.

**Текущее состояние:** публикация счётчика со STM32 в ROS 2 и его отображение в Foxglove подтверждены. Частота публикации — 1 Гц.

## Архитектура системы

```mermaid
flowchart TD
    subgraph MCU["STM32F407VET6 · JZ-F407VET6"]
        APP["micro-ROS Client<br/>Publisher: /stm32_counter"]
        OS["FreeRTOS · CMSIS-RTOS V2"]
        ETH["LwIP · UDP · DP83848<br/>192.168.1.200"]
        APP --> OS --> ETH
    end

    subgraph VM["Ubuntu · VirtualBox · 192.168.1.122"]
        subgraph DOCKER["Docker Compose · host networking"]
            AGENT["micro-ROS Agent · Jazzy<br/>UDP :8888"]
            ROS["ROS 2 Jazzy<br/>/stm32_counter"]
            BRIDGE["Foxglove Bridge"]
            AGENT <--> ROS
            ROS --> BRIDGE
        end
    end

    ETH <-->|Ethernet · UDP / XRCE-DDS| AGENT
    BRIDGE -->|WebSocket| FOX["Foxglove Studio<br/>Визуализация данных"]
```

micro-ROS Agent связывает клиент на микроконтроллере с ROS 2. Foxglove Bridge предоставляет доступ к топикам ROS 2 из Foxglove Studio. Виртуальная машина подключена к локальной сети через сетевой мост (Bridged Adapter).

## 1. Конфигурация оборудования и сети

| Параметр | Значение |
|---|---|
| Отладочная плата | JZ-F407VET6 |
| Микроконтроллер | STM32F407VET6 |
| Частота SYSCLK | 160 МГц |
| Ethernet PHY | DP83848 |
| Интерфейс MAC–PHY | RMII, 50 МГц |
| PHY Address | 1 |
| IP STM32 | `192.168.1.200` (статический) |
| Маска подсети | `255.255.255.0` |
| IP Ubuntu / Agent | `192.168.1.122` |
| Транспорт micro-ROS | UDP/IPv4 |
| Порт Agent | `8888` |
| ROS 2 / micro-ROS | Jazzy |
| Среда разработки | STM32CubeIDE (Windows) |

## 2. Интерфейс ROS 2

| Параметр | Значение |
|---|---|
| Узел (Node) | `/stm32_node` |
| Топик (Publisher) | `/stm32_counter` |
| Тип сообщения | `std_msgs/msg/Int32` |
| Частота | 1 Гц |
| Содержимое | Счётчик: 0, 1, 2, … |

Пока реализовано направление передачи данных **STM32 → ROS 2 → Foxglove**. Приём команд и автоматическое восстановление сессии после потери Agent — следующие этапы разработки.

## 3. Настройки STM32CubeMX, которые необходимо сохранить

| Параметр | Рабочее значение |
|---|---|
| ETH | RMII |
| LwIP | Enabled |
| LwIP DHCP | Disabled |
| LwIP UDP | Enabled |
| `MEMP_NUM_UDP_PCB` | 15 |
| `LWIP_SO_RCVTIMEO` | 1 |
| FreeRTOS | CMSIS-RTOS V2 |
| FreeRTOS Heap | 32768 байт |
| Схема управления памятью | `heap_4` |
| Стек `defaultTask` | 3000 слов = 12000 байт |
| Приоритет `defaultTask` | `osPriorityNormal` |
| Стек потока Ethernet | 2048 байт |
| Приоритет ETH IRQ | 5 |
| `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` | 5 |

### Изменения, которые важно не потерять

- `Core/Src/main.c`: задержка `HAL_Delay(2000)` перед запуском планировщика, сохранённая в `USER CODE BEGIN 2`.
- `LWIP/Target/ethernetif.c`: `INTERFACE_THREAD_STACK_SIZE (2048)` в секции `USER CODE BEGIN OS_THREAD_STACK_SIZE_WITH_RTOS`.
- `LWIP/Target/lwipopts.h`: включение `LWIP_SO_RCVTIMEO` в пользовательской секции, если параметр не доступен в CubeMX.
- `Core/Src/freertos.c`: прикладная логика micro-ROS в `StartDefaultTask()` и пользовательских секциях Includes, Variables и FunctionPrototypes.

Сохранять изменения автогенерируемого кода внутри блоков `USER CODE BEGIN` / `USER CODE END`. Размеры стеков и задержки приведены для текущей рабочей конфигурации, а не как универсальные настройки всех проектов STM32.

## 4. Структура проекта

```text
<проект STM32CubeIDE>/
├── Core/
│   ├── Inc/
│   │   └── FreeRTOSConfig.h
│   └── Src/
│       ├── main.c
│       ├── freertos.c
│       └── microros/
│           ├── microros_time.c
│           ├── microros_allocators.c
│           ├── custom_memory_manager.c
│           └── udp_transport.c
├── Drivers/
├── LWIP/
│   ├── App/
│   │   └── lwip.c
│   └── Target/
│       ├── ethernetif.c
│       └── lwipopts.h
├── Middlewares/
│   ├── Third_Party/
│   └── micro_ros/
│       ├── include/
│       └── libmicroros.a
├── .project
├── .cproject
├── .settings/
├── *.ioc
├── STM32F407VETX_FLASH.ld
├── STM32F407VETX_RAM.ld
└── README.md
```

### Назначение файлов micro-ROS

| Файл | Назначение |
|---|---|
| `libmicroros.a` и `include/` | Статическая библиотека micro-ROS для целевого микроконтроллера |
| `microros_time.c` | Поддержка времени |
| `microros_allocators.c` | Функции выделения памяти |
| `custom_memory_manager.c` | Менеджер памяти |
| `udp_transport.c` | Обмен UDP-пакетами через LwIP |
| `freertos.c` | Инициализация LwIP, регистрация транспорта, ожидание Agent, создание Node и Publisher, отправка сообщений |

Адрес Agent задаётся в `freertos.c`:

```c
static char agent_ip[] = "192.168.1.122";
```

В `udp_transport.c` порт задаётся как `UDP_PORT = 8888`. При изменении адреса или порта необходимо согласовать настройки обеих сторон. При регистрации транспорта через `rmw_uros_set_custom_transport()` для UDP используется первый аргумент `false` (без потокового framing).

### Подключение библиотеки в STM32CubeIDE

| Раздел | Значение |
|---|---|
| GCC Compiler → Include paths | `${ProjDirPath}/Middlewares/micro_ros/include` |
| GCC Linker → Libraries (-l) | `microros` |
| GCC Linker → Library search path (-L) | `${ProjDirPath}/Middlewares/micro_ros` |

Библиотека, заголовки и дополнительные исходные файлы взяты из ветки Jazzy репозитория [micro_ros_stm32cubemx_utils](https://github.com/micro-ROS/micro_ros_stm32cubemx_utils/tree/jazzy). При изменении параметров ABI целевого процессора, конфигурации micro-ROS или набора типов сообщений необходимо использовать совместимую библиотеку.

### Сборка библиотеки micro-ROS через Docker и перенос в STM32CubeIDE

Сборка библиотеки для микроконтроллера выполняется **отдельно** от запуска ROS 2 и Agent. Docker здесь используется как готовое окружение кросс-компиляции. На STM32 устанавливается не Docker, а прошивка, слинкованная с полученной библиотекой.

```mermaid
flowchart TD
    WIN["Рабочий проект STM32CubeIDE<br/>Windows"]
    SHARE["Общая папка VirtualBox<br/>/mnt/stm32"]
    COPY["Сборочная копия на Linux<br/>~/stm32_microros_build"]
    REPO["micro_ros_stm32cubemx_utils<br/>ветка jazzy"]
    BUILD["Docker: micro_ros_static_library_builder:jazzy"]
    ART["libmicroros.a + include/"]
    EXTRA["Четыре дополнительных исходника<br/>включая UDP-транспорт"]
    WIN --> SHARE --> COPY
    COPY --> BUILD
    REPO --> BUILD --> ART
    REPO --> EXTRA
    ART --> IDE["Рабочий проект STM32CubeIDE"]
    EXTRA --> IDE
    IDE --> FW["Сборка и прошивка STM32F407"]
```

#### Шаг 1. Подготовка общей папки и сборочной копии

В VirtualBox настроить общую папку `stm32`, указывающую на отдельную рабочую копию проекта STM32CubeIDE в Windows, с точкой монтирования в Ubuntu `/mnt/stm32`. Общая папка должна быть доступна для записи; в Ubuntu нужны Guest Additions и соответствующие права группы `vboxsf`.

Если общая папка ещё не настроена, после её добавления в VirtualBox в Ubuntu можно установить необходимые гостевые утилиты и добавить пользователя в группу:

```bash
sudo apt update
sudo apt install virtualbox-guest-utils
sudo usermod -aG vboxsf "$USER"
sudo reboot
```

Все следующие команды выполнить **в терминале Ubuntu, не в контейнере ROS 2**. Перед копированием убедиться, что `/mnt/stm32` — именно рабочая копия проекта, а не единственный оригинал.

При первой сборке создать новую сборочную папку и скопировать туда весь проект, в том числе скрытый файл `.cproject`:

```bash
mkdir ~/stm32_microros_build && \
cp -r /mnt/stm32/. ~/stm32_microros_build/ && \
cd ~/stm32_microros_build
```

Не использовать эти команды для перезаписи существующей сборочной копии. Для повторной сборки с изменёнными настройками создать отдельную свежую копию и соответственно изменить путь в командах.

Библиотека собирается на файловой системе Ubuntu, а не непосредственно в общей папке VirtualBox. Это позволяет избежать ограничений общей папки на права доступа и символические ссылки.

#### Шаг 2. Получение исходников и Docker-образа

```bash
cd ~/stm32_microros_build

git clone -b jazzy https://github.com/micro-ROS/micro_ros_stm32cubemx_utils.git

docker pull microros/micro_ros_static_library_builder:jazzy
```

Репозиторий содержит конфигурацию сборки для STM32CubeMX/STM32CubeIDE, а также дополнительные исходники адаптации micro-ROS к FreeRTOS и UDP.

#### Шаг 3. Сборка статической библиотеки

```bash
cd ~/stm32_microros_build

docker run --rm \
  -v "$PWD:/project" \
  --env MICROROS_LIBRARY_FOLDER=micro_ros_stm32cubemx_utils/microros_static_library_ide \
  microros/micro_ros_static_library_builder:jazzy
```

- `-v "$PWD:/project"` передаёт локальную сборочную копию проекта в контейнер.
- `MICROROS_LIBRARY_FOLDER` выбирает способ сборки для STM32CubeIDE.
- `--rm` удаляет контейнер после завершения работы. Сгенерированные файлы сохраняются в смонтированном каталоге проекта.

Результат создаётся в:

```text
~/stm32_microros_build/
└── micro_ros_stm32cubemx_utils/
    └── microros_static_library_ide/
        └── libmicroros/
            ├── libmicroros.a
            ├── include/
            ├── available_ros2_types
            └── built_packages
```

`available_ros2_types` содержит перечень доступных типов сообщений, а `built_packages` — список собранных пакетов. В выполненной ранее сборке архива `libmicroros.a` его размер составил около 16 МБ. Это размер статической библиотеки на диске, а не объём готовой прошивки во Flash.

#### Шаг 4. Перенос библиотеки в рабочий проект

Для **первого подключения в чистой рабочей копии** выполнить из Ubuntu:

```bash
cd ~/stm32_microros_build

LIB_DIR=micro_ros_stm32cubemx_utils/microros_static_library_ide/libmicroros

mkdir -p /mnt/stm32/Middlewares/micro_ros

cp -r "$LIB_DIR/include" /mnt/stm32/Middlewares/micro_ros/
cp "$LIB_DIR/libmicroros.a" /mnt/stm32/Middlewares/micro_ros/
```

При обновлении существующей библиотеки сначала сделать резервную копию, затем заменить `libmicroros.a` и весь каталог `include/` согласованным комплектом из одной сборки. Не смешивать старые и новые заголовки.

#### Шаг 5. Перенос дополнительных исходников для UDP

```bash
cd ~/stm32_microros_build

EXTRA=micro_ros_stm32cubemx_utils/extra_sources

mkdir -p /mnt/stm32/Core/Src/microros

cp "$EXTRA/microros_time.c" \
   "$EXTRA/microros_allocators.c" \
   "$EXTRA/custom_memory_manager.c" \
   "$EXTRA/microros_transports/udp_transport.c" \
   /mnt/stm32/Core/Src/microros/
```

Эти команды предназначены для первого подключения. При обновлении сохранить собственные изменения транспорта, в частности адресацию, порт и согласованную сигнатуру callback-функций. Для используемой библиотеки Jazzy запись транспорта должна принимать `const uint8_t *buf` в `cubemx_transport_write()`; объявление и определение функции должны совпадать.

#### Шаг 6. Подключение в STM32CubeIDE

1. Открыть рабочий проект в STM32CubeIDE под Windows, обновить дерево файлов (F5).
2. Убедиться, что четыре файла `Core/Src/microros/*.c` входят в сборку проекта.
3. Добавить путь заголовков в GCC Compiler → Include paths:

       ${ProjDirPath}/Middlewares/micro_ros/include

4. В GCC Linker → Libraries добавить `microros` (без префикса `lib` и расширения `.a`), в Library search path:

       ${ProjDirPath}/Middlewares/micro_ros

5. Сохранить настройки памяти и LwIP из раздела 3. В частности, для работы UDP-транспорта требуется `LWIP_SO_RCVTIMEO = 1`. При ручном переопределении в `LWIP/Target/lwipopts.h`:

   ```c
   /* USER CODE BEGIN 1 */
   #undef LWIP_SO_RCVTIMEO
   #define LWIP_SO_RCVTIMEO 1
   /* USER CODE END 1 */
   ```

6. Подключить пользовательский транспорт и прикладную логику micro-ROS в `Core/Src/freertos.c`: настройка памяти, регистрация UDP callback-функций, ожидание Agent, создание Node и Publisher. Существующий UDP Echo Server заменить прикладной логикой micro-ROS.
7. Собрать прошивку в STM32CubeIDE и записать на плату.

Таким образом, сборочный Docker-контейнер нужен только для получения или пересборки библиотеки. Для обычной работы готовой прошивки используется отдельный Agent из раздела 5.

## 5. Серверная часть — Docker Compose

Каталог Ubuntu: `~/ros_docker`. Виртуальной машине нужен доступ к той же локальной сети, что и STM32. Режим `network_mode: host` использует сеть Ubuntu, а не Windows.

### Структура каталога Ubuntu

```text
~/ros_docker/
├── Dockerfile
├── compose.yaml
└── ws/
    └── src/                # исходники пакетов ROS 2, если используются
```

### Dockerfile — сборка собственного образа ROS 2

Файл `Dockerfile` (без расширения) находится рядом с `compose.yaml` и определяет состав образа `my/ros:jazzy`. Сервис `ros` собирает этот образ из текущего каталога, а сервис `foxglove` использует тот же образ. micro-ROS Agent запускается из отдельного готового образа и не требует установки в `my/ros:jazzy`.

```dockerfile
FROM ros:jazzy

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    git \
    nano \
    iproute2 \
    python3-colcon-common-extensions \
    python3-rosdep \
    ros-jazzy-foxglove-bridge \
    ros-jazzy-demo-nodes-cpp \
    && rm -rf /var/lib/apt/lists/*

RUN echo "source /opt/ros/jazzy/setup.bash" >> /root/.bashrc \
    && echo '[ -f /root/ws/install/setup.bash ] && source /root/ws/install/setup.bash' >> /root/.bashrc

WORKDIR /root/ws

CMD ["bash"]
```

#### Назначение установленных пакетов

| Пакет | Назначение |
|---|---|
| `build-essential` | Компиляторы C/C++, make и инструменты сборки |
| `git` | Работа с репозиториями исходного кода |
| `nano` | Текстовый редактор в контейнере |
| `iproute2` | Сетевые утилиты Linux |
| `python3-colcon-common-extensions` | Сборка пакетов ROS 2 с помощью colcon |
| `python3-rosdep` | Управление зависимостями пакетов ROS 2 |
| `ros-jazzy-foxglove-bridge` | WebSocket-мост между ROS 2 и Foxglove Studio |
| `ros-jazzy-demo-nodes-cpp` | Демонстрационные C++-узлы ROS 2 |

Базовый образ `ros:jazzy` содержит ROS 2 Jazzy. Переменная `DEBIAN_FRONTEND=noninteractive` отключает интерактивные запросы установки пакетов, `--no-install-recommends` ограничивает дополнительные зависимости, а удаление списков apt уменьшает размер образа.

При открытии интерактивной оболочки Bash настройки ROS 2 загружаются из `/opt/ros/jazzy/setup.bash`. Настройки собственных собранных пакетов из `/root/ws/install/setup.bash` подключаются только при наличии этого файла.

Каталог `ws/` на Ubuntu монтируется в контейнер как `/root/ws`. Поэтому исходники и результаты сборки в этой рабочей области сохраняются при пересоздании контейнера.

### Compose-конфигурация

Рабочая конфигурация сервисов:

```yaml
services:
  ros:
    build: .
    image: my/ros:jazzy
    network_mode: host
    ipc: host
    stdin_open: true
    tty: true
    working_dir: /root/ws
    volumes:
      - ./ws:/root/ws
    command: bash

  foxglove:
    image: my/ros:jazzy
    network_mode: host
    ipc: host
    restart: unless-stopped
    command: ros2 launch foxglove_bridge foxglove_bridge_launch.xml

  microros:
    image: microros/micro-ros-agent:jazzy
    network_mode: host
    ipc: host
    restart: unless-stopped
    command: udp4 --port 8888 -v4
```

### Сборка и запуск серверной части

При первом запуске или после изменения Dockerfile сначала собрать образ для сервиса `ros`, затем запустить все сервисы:

```bash
cd ~/ros_docker
docker compose build ros
docker compose up -d
```

При обычном запуске достаточно `docker compose up -d`. Образ `my/ros:jazzy` общий для сервисов `ros` и `foxglove`; образ Agent — `microros/micro-ros-agent:jazzy`.

Для работы с ROS 2 открыть оболочку сервиса `ros`:

```bash
docker compose exec ros bash
```

## 6. Что нужно сохранить для переноса или восстановления проекта

- Полную рабочую папку STM32CubeIDE: исходники, `.ioc`, скрытые файлы настроек `.project`, `.cproject`, `.settings`, linker scripts, `libmicroros.a` и весь каталог её заголовочных файлов.
- Серверный проект `~/ros_docker`: Compose-файл, Dockerfile и рабочую область `ws/`.
- Настройки VirtualBox: Bridged Adapter и общую папку `stm32`, смонтированную в Ubuntu как `/mnt/stm32`.
- Сборку библиотеки выполняли в отдельной Linux-копии проекта: `~/stm32_microros_build`.
- Образы не путать: `microros/micro_ros_static_library_builder:jazzy` служит для сборки библиотеки, а `microros/micro-ros-agent:jazzy` — для работы Agent.
- При переносе сохранить согласованность версий ROS 2, Agent и библиотеки micro-ROS. При возможности зафиксировать точный коммит исходников и версии образов.
- Перед повторной генерацией кода CubeMX создавать резервную копию рабочего проекта.

## 7. Дальнейшее развитие

- [x] Ethernet, FreeRTOS и LwIP.
- [x] micro-ROS Agent и пользовательский UDP-транспорт.
- [x] Первый Publisher и визуализация в Foxglove.
- [ ] Subscriber и управление выходами STM32.
- [ ] Автоматическое восстановление связи с Agent.
- [ ] Публикация данных датчиков и собственные типы сообщений.
