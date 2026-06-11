CC ?= clang
BUILD := build
INCLUDES := -Iinclude/ai -Iinclude/application -Iinclude/devices -Iinclude/platform -Iinclude/services
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror -g -fsanitize=address,undefined \
	-fno-omit-frame-pointer $(INCLUDES)
LDFLAGS := -fsanitize=address,undefined -lm
CORE := src/ai/ai_person_detector.c src/app/actuator_arbitrator.c \
	src/app/safety_state_machine.c src/drivers/can_transceiver.c \
	src/drivers/door_switch.c src/drivers/fsr406.c src/drivers/tmp117.c \
	src/services/distance_filter.c src/services/dtc_service.c \
	src/services/health_monitor.c src/services/protocol.c \
	src/services/sensor_freshness.c src/services/speed_estimator.c \
	src/services/upgrade_manager.c

.PHONY: all test demo linux-check freertos-check board-check monitor clean

all: test

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/unit_tests: $(BUILD) $(CORE) tests/test_main.c
	$(CC) $(CFLAGS) $(CORE) tests/test_main.c $(LDFLAGS) -o $@

$(BUILD)/host_sim: $(BUILD) $(CORE) host_sim/main.c
	$(CC) $(CFLAGS) $(CORE) host_sim/main.c $(LDFLAGS) -o $@

test: $(BUILD)/unit_tests
	./$(BUILD)/unit_tests

demo: $(BUILD)/host_sim
	./$(BUILD)/host_sim

linux-check:
	PYTHONPYCACHEPREFIX=/tmp/school_bus_pycache python3 -m py_compile \
		linux_monitor/app.py linux_monitor/protocol.py
	PYTHONPYCACHEPREFIX=/tmp/school_bus_pycache python3 -m unittest \
		discover -s linux_monitor/tests -v

freertos-check:
	$(CC) -std=c11 -Wall -Wextra -Wpedantic -Werror -fsyntax-only \
		-Itests/freertos_stub $(INCLUDES) \
		firmware/freertos/application_tasks.c \
		firmware/platform/stm32n6_runtime_hooks.c \
		firmware/platform/cube_freertos_entry.c

board-check:
	$(CC) -std=c11 -Wall -Wextra -Wpedantic -Werror -fsyntax-only \
		-Ifirmware/bsp $(INCLUDES) firmware/bsp/board_port_stm32n6570_dk.c

monitor:
	python3 linux_monitor/app.py --source simulation

clean:
	rm -rf $(BUILD)
