#
# Makefile
#

.DEFAULT_GOAL := all

CC              ?= gcc
CXX             ?= g++
LVGL_DIR_NAME   ?= lvgl
LVGL_DIR        ?= .
HOST_ARCH       := $(shell uname -m)
USE_SDL         ?= $(if $(filter x86_64 amd64 i%86,$(HOST_ARCH)),1,0)
ARCH_CFLAGS     ?=
AARCH64_IMAGE   ?= lvgl-rpi3-aarch64:bookworm
AARCH64_BUILD_DIR ?= ./build-aarch64

WARNINGS        := -Wall -Wshadow -Wundef -Wmissing-prototypes -Wno-discarded-qualifiers -Wextra -Wno-unused-function -Wno-error=strict-prototypes -Wpointer-arith \
                   -fno-strict-aliasing -Wno-error=cpp -Wuninitialized -Wmaybe-uninitialized -Wno-unused-parameter -Wno-missing-field-initializers -Wtype-limits \
                   -Wsizeof-pointer-memaccess -Wno-format-nonliteral -Wno-cast-qual -Wunreachable-code -Wno-switch-default -Wreturn-type -Wmultichar -Wformat-security \
                   -Wno-ignored-qualifiers -Wno-error=pedantic -Wno-sign-compare -Wno-error=missing-prototypes -Wdouble-promotion -Wclobbered -Wdeprecated -Wempty-body \
                   -Wshift-negative-value -Wstack-usage=2048 -Wno-unused-value -std=gnu99
CFLAGS          ?= -O3 -g -MMD -MP -I$(LVGL_DIR)/ -Isrc -I$(BUILD_DIR) -DAPP_USE_SDL=$(USE_SDL) $(ARCH_CFLAGS) $(WARNINGS)
LDFLAGS         ?= -lm -lgps -pthread

ifeq ($(USE_SDL),1)
LDFLAGS         += -lSDL2
endif

BIN             = main
BUILD_DIR       = ./build
BUILD_OBJ_DIR   = $(BUILD_DIR)/obj
BUILD_BIN_DIR   = $(BUILD_DIR)/bin
BUILD_CONFIG    = $(BUILD_DIR)/.config-USE_SDL-$(USE_SDL)

prefix          ?= /usr
bindir          ?= $(prefix)/bin

# Collect source files recursively
CSRCS           := $(shell find src -type f -name '*.c')
CXXSRCS         := $(shell find src -type f -name '*.cpp')

# Git version, resolved once at build time and embedded via a generated header
GIT_VERSION     := $(shell git -C $(CURDIR) describe --always --dirty 2>/dev/null || echo unknown)

# Include LVGL sources
include $(LVGL_DIR)/lvgl/lvgl.mk

OBJEXT          ?= .o

COBJS           = $(CSRCS:.c=$(OBJEXT))
CXXOBJS         = $(CXXSRCS:.cpp=$(OBJEXT))
AOBJS           = $(ASRCS:.S=$(OBJEXT))

SRCS            = $(ASRCS) $(CSRCS) $(CXXSRCS)
OBJS            = $(AOBJS) $(COBJS) $(CXXOBJS)
TARGET          = $(addprefix $(BUILD_OBJ_DIR)/, $(patsubst ./%, %, $(OBJS)))
DEPFILES        = $(TARGET:.o=.d)

-include $(DEPFILES)

all: default

.PHONY: all default clean clean-aarch64 install uninstall aarch64 docker-image-aarch64 docker-aarch64

aarch64:
	$(MAKE) default CC=aarch64-linux-gnu-gcc CXX=aarch64-linux-gnu-g++ USE_SDL=0 ARCH_CFLAGS="-mcpu=cortex-a53" BUILD_DIR=$(AARCH64_BUILD_DIR)

docker-image-aarch64:
	docker build -f docker/Dockerfile.aarch64 -t $(AARCH64_IMAGE) docker

docker-aarch64: docker-image-aarch64
	docker run --rm --user "$$(id -u):$$(id -g)" -e HOME=/tmp -v "$(CURDIR):/workspace" -w /workspace $(AARCH64_IMAGE) make -j$$(nproc) aarch64 GIT_VERSION="$(GIT_VERSION)"

$(BUILD_CONFIG):
	@mkdir -p $(BUILD_DIR)
	@rm -f $(BUILD_DIR)/.config-USE_SDL-*
	@touch $@

$(BUILD_DIR)/version.h: FORCE
	@mkdir -p $(BUILD_DIR)
	@echo '#define APP_GIT_VERSION "$(GIT_VERSION)"' > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

.PHONY: FORCE
FORCE:

$(BUILD_OBJ_DIR)/src/dash_status/dash_status.o: $(BUILD_DIR)/version.h

$(BUILD_OBJ_DIR)/%.o: %.c lv_conf.h $(BUILD_CONFIG)
	@mkdir -p $(dir $@)
	@$(CC)  $(CFLAGS) -c $< -o $@
	@echo "CC  $<"

$(BUILD_OBJ_DIR)/%.o: %.cpp lv_conf.h $(BUILD_CONFIG)
	@mkdir -p $(dir $@)
	@$(CXX)  $(CFLAGS) -c $< -o $@
	@echo "CXX $<"

$(BUILD_OBJ_DIR)/%.o: %.S lv_conf.h $(BUILD_CONFIG)
	@mkdir -p $(dir $@)
	@$(CC)  $(CFLAGS) -c $< -o $@
	@echo "AS  $<"

default: $(TARGET)
	@mkdir -p $(dir $(BUILD_BIN_DIR)/)
	$(CXX) -o $(BUILD_BIN_DIR)/$(BIN) $(TARGET) $(LDFLAGS)

clean:
	rm -rf $(BUILD_DIR)

clean-aarch64:
	rm -rf $(AARCH64_BUILD_DIR)

install:
	install -d $(DESTDIR)$(bindir)
	install $(BUILD_BIN_DIR)/$(BIN) $(DESTDIR)$(bindir)

uninstall:
	$(RM) -r $(addprefix $(DESTDIR)$(bindir)/,$(BIN))

