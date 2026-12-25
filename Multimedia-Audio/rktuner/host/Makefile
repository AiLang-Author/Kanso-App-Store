# Build the rktuner LV2 bundle against Kanso's kits.
# The UI is the Haiku BView. This Makefile does not build the Deskbar app.

KANSO_SOURCES_DIR ?= $(dir $(lastword $(MAKEFILE_LIST)))../../../sources
RKTUNER_DIR ?= $(KANSO_SOURCES_DIR)/rktuner
RKTUNER_LV2_STAGE ?= $(KANSO_SOURCES_DIR)/LV2-renku/build/stage
KANSO_SRC ?= $(KANSO_OS_DIR)/src/kanso
KANSO_BUILD ?= $(KANSO_OS_DIR)/build
OUT ?= $(KANSO_BUILD)/ports/rktuner/rktuner.lv2

CC ?= gcc
CXX ?= g++
PKG_CONFIG_PATH := $(RKTUNER_LV2_STAGE)/lib/pkgconfig
LV2_CFLAGS := $(shell PKG_CONFIG_PATH=$(PKG_CONFIG_PATH) pkg-config --cflags lv2)

KITS := \
	-I$(KANSO_SRC)/libs/include \
	-I$(KANSO_SRC)/libs/include/flat \
	-I$(KANSO_SRC)/kits/support \
	-I$(KANSO_SRC)/kits/app \
	-I$(KANSO_SRC)/kits/interface \
	-I$(KANSO_SRC)/kits/storage \
	-I$(KANSO_SRC)/kits/locale \
	-I$(KANSO_SRC)/kits/shared \
	-I$(KANSO_SRC)/kits/translation \
	-I$(KANSO_SRC)/kits/tracker \
	-I$(KANSO_SRC)/libs/libkanso

BE := $(KANSO_BUILD)/kanso-lib/libbe.so
TRANSLATION := $(KANSO_BUILD)/kanso-lib/libtranslation.so

PNGS := $(wildcard $(RKTUNER_DIR)/gui/*.png)

.PHONY: all
all: $(OUT)/rktuner.so $(OUT)/rktuner_ui.so $(OUT)/manifest.ttl $(OUT)/rktuner.ttl $(OUT)/gui/.stamp

$(OUT)/rktuner.so: $(RKTUNER_DIR)/src/rktuner.c
	mkdir -p $(OUT)
	$(CC) -std=c99 -O2 -fPIC -shared -o $@ $< $(LV2_CFLAGS) -lm

$(OUT)/rktuner_ui.so: $(RKTUNER_DIR)/src/rktuner_ui.cpp
	mkdir -p $(OUT)
	$(CXX) -std=c++17 -O2 -fPIC -shared -D__HAIKU__ -Wno-multichar \
		$(LV2_CFLAGS) $(KITS) -o $@ $< $(BE) $(TRANSLATION)

$(OUT)/manifest.ttl: $(RKTUNER_DIR)/src/manifest.ttl
	mkdir -p $(OUT)
	cp $< $@

$(OUT)/rktuner.ttl: $(RKTUNER_DIR)/src/rktuner.ttl
	mkdir -p $(OUT)
	cp $< $@

$(OUT)/gui/.stamp: $(PNGS)
	mkdir -p $(OUT)/gui
	cp $(PNGS) $(OUT)/gui/
	touch $@
