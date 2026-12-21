APP_NAME = bad_apple
APP_ICON = src/icon.png

OUTPUT_DIR = output

EXTERNAL_DATA = src/data.rle

SOURCES = $(addprefix src/,\
  main.c \
	storage.c \
)

# Configuration
Q ?= @
PLATFORM ?= simulator

ifeq ($(PLATFORM),device)
  CC = arm-none-eabi-gcc
  LINK_GC = 1
  LTO = 1
else
  LIBS =
  LD_DYNAMIC_LOOKUP_FLAG = -Wl,-undefined,dynamic_lookup

	CC = gcc
	GDB = gdb --args
	SIMULATOR_FILENAME := $(shell cat ./simulator)

  LINK_GC = 0
  LTO = 0
  SIMULATOR ?= $(SIMULATOR_FILENAME)
endif

NWLINK = npx --yes -- nwlink
BUILD_DIR = $(OUTPUT_DIR)/$(PLATFORM)

define object_for
  $(addprefix $(BUILD_DIR)/,$(addsuffix .o,$(basename $(1))))
endef


CFLAGS = $(shell $(NWLINK) eadk-cflags-$(PLATFORM)) -MMD -MP
LDFLAGS = $(shell $(NWLINK) eadk-ldflags-$(PLATFORM))

ifeq ($(PLATFORM),device)
  CFLAGS += -Os # -Ofast
  # LDFLAGS += --specs=nano.specs
  LDFLAGS += --specs=nosys.specs # Using full-flegded newlib for advanced sprintf
else
  CFLAGS += -O0 -g
  LDFLAGS += $(LD_DYNAMIC_LOOKUP_FLAG)
endif

ifeq ($(LINK_GC),1)
  CFLAGS += -fdata-sections -ffunction-sections
  LDFLAGS += -Wl,-e,main -Wl,-u,eadk_app_name -Wl,-u,eadk_app_icon -Wl,-u,eadk_api_level
  LDFLAGS += -Wl,--gc-sections
endif

ifeq ($(LTO),1)
  CFLAGS += -flto -fno-fat-lto-objects -fwhole-program -fvisibility=internal
  LDFLAGS += -flinker-output=nolto-rel
endif

# External data
ifdef EXTERNAL_DATA
  ifeq ($(PLATFORM),device)
    EXTERNAL_DATA_INPUT = --external-data $(EXTERNAL_DATA)
  else
    EXTERNAL_DATA_INPUT = --nwb-external-data $(EXTERNAL_DATA)
  endif
else
  EXTERNAL_DATA =
  EXTERNAL_DATA_INPUT =
endif

ifeq ($(PLATFORM),device)

.PHONY: build
build: $(BUILD_DIR)/$(APP_NAME).nwa

.PHONY: run
run: $(BUILD_DIR)/$(APP_NAME).nwa $(EXTERNAL_DATA)
	@echo "INSTALL $<"
	arm-none-eabi-strip --strip-debug output/device/bad_apple.nwa
	$(Q) $(NWLINK) install-nwa $(EXTERNAL_DATA_INPUT) $<

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.nwa $(EXTERNAL_DATA)
	@echo "BIN     $@"
	$(Q) $(NWLINK) nwa-bin $(EXTERNAL_DATA_INPUT) $< $@

$(BUILD_DIR)/%.elf: $(BUILD_DIR)/%.nwa $(EXTERNAL_DATA)
	@echo "ELF     $@"
	$(Q) $(NWLINK) nwa-elf $(EXTERNAL_DATA_INPUT) $< $@

$(BUILD_DIR)/$(APP_NAME).nwa: $(call object_for,$(SOURCES)) $(BUILD_DIR)/icon.o
	@echo "LD      $@"
	$(Q) $(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

else

.PHONY: build
build: $(BUILD_DIR)/$(APP_NAME).nwb

$(BUILD_DIR)/$(APP_NAME).nwb: $(call object_for,$(SOURCES)) $(LIBS)
	@echo "LD      $@"
	$(Q) $(CC) $(CFLAGS) $(call object_for,$(SOURCES)) $(LDFLAGS) -o $@

.PHONY: run
run: $(BUILD_DIR)/$(APP_NAME).nwb $(EXTERNAL_DATA)
	@echo "RUN     $<"
	strip -K main output/simulator/bad_apple.nwb
	$(Q) $(SIMULATOR) --nwb $< $(EXTERNAL_DATA_INPUT)

.PHONY: debug
debug: $(BUILD_DIR)/$(APP_NAME).nwb $(EXTERNAL_DATA)
	@echo "DEBUG   $<"
	$(Q) $(GDB) $(SIMULATOR) --nwb $< $(EXTERNAL_DATA_INPUT)

endif

DEPS:=$(subst .o,.d,$(call object_for, $(SOURCES)))
-include $(DEPS)

$(addprefix $(BUILD_DIR)/,%.o): %.c | $(BUILD_DIR)
	@echo "CC      $<"
	$(Q) $(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/icon.o: $(APP_ICON)
	@echo "ICON    $<"
	$(Q) $(NWLINK) png-icon-o $< $@

.PRECIOUS: $(BUILD_DIR)
$(BUILD_DIR):
	mkdir -p $@/src

.PHONY: clean
clean:
	@echo "CLEAN"
	$(Q) rm -rf $(BUILD_DIR)

