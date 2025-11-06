# IO Delayer - Kernel Module and CLI Tool Makefile

# Kernel module configuration
obj-m += io_delayer.o
KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

# CLI tool configuration
CLI_SRC := io-delayer-cli.c
CLI_BIN := io-delayer-cli
CC := gcc
CFLAGS := -Wall -Wextra -O2

.PHONY: all kernel cli clean install uninstall load unload reload test

all: kernel cli

kernel:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

cli: $(CLI_BIN)

$(CLI_BIN): $(CLI_SRC)
	$(CC) $(CFLAGS) -o $@ $<

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f $(CLI_BIN)
	rm -f *.ko *.mod *.mod.c *.o .*.cmd Module.symvers modules.order

install: kernel cli
	$(MAKE) -C $(KDIR) M=$(PWD) modules_install
	install -m 755 $(CLI_BIN) /usr/local/bin/
	depmod -a

uninstall:
	rm -f /lib/modules/$(shell uname -r)/extra/io_delayer.ko
	rm -f /usr/local/bin/$(CLI_BIN)
	depmod -a

load:
	insmod io_delayer.ko

unload:
	rmmod io_delayer

reload: unload load

test: cli
	@echo "Testing CLI tool..."
	./$(CLI_BIN) get || echo "Module not loaded - run 'make load' first"
	@echo "Testing file operations with delay (run 'make load' and set delay first)..."
	@echo "Creating test file..."
	echo "test data" > test_file.txt
	@echo "Reading test file..."
	cat test_file.txt > /dev/null
	@echo "Test completed. Check timing with different delay values."

.PHONY: kernel cli test
