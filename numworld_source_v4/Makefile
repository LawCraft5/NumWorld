CC = arm-none-eabi-gcc
NWLINK = npx --yes -- nwlink@0.0.19
CFLAGS = -std=c99 $(shell $(NWLINK) eadk-cflags-device) -Os -Wall -ffunction-sections -fdata-sections
LDFLAGS = -Wl,--relocatable -nostartfiles --specs=nano.specs -Wl,-e,main -Wl,-u,eadk_app_name -Wl,-u,eadk_app_icon -Wl,-u,eadk_api_level -Wl,--gc-sections

numworld.nwa: src/main.c icon.o
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

icon.o: src/icon.png
	$(NWLINK) png-icon-o $< $@
