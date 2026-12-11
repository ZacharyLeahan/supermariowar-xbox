# Invoke from the repository root with make -f xbox/Makefile.
XODK_TITLE := Super Mario War
XODK_TITLE_ID := 534D5732
XODK_MEMORY_128MB ?= yes
XODK_EXCEPTIONS := yes
XODK_BUILD_DIR ?= build-xbox
XODK_SOURCES := $(shell find src/common src/smw -name '*.cpp' ! -path '*/platform/network/enet/*' ! -name 'MenuTemplate.cpp')
XODK_SOURCES += xbox/controllers.cpp xbox/controller_indicator.cpp xbox/tileset_atlas.cpp xbox/tileset_image.cpp
XODK_CXXFLAGS_EXTRA := -DSMW_SCREEN_FORMAT=SDL_PIXELFORMAT_RGB565 -DNDEBUG -DNETWORK_DISABLED -DSDL_MAIN_HANDLED -Wno-c++11-narrowing
XODK_CXXFLAGS_EXTRA += -Isrc/common -Isrc/common_netplay -Isrc/smw -Ixbox -Ixbox/include -I$(TOML11_DIR)/include
XODK_CXXFLAGS_EXTRA += -DGIT_REVISION=\"$(shell git rev-parse --short HEAD)\" -DGIT_DATE=\"$(shell git log -1 --format=%cs)\"
ifeq ($(wildcard $(TOML11_DIR)/include/toml.hpp),)
$(error Set TOML11_DIR to the toml11 v4.4.0 checkout)
endif
include $(XODK_DIR)/xodk.mk
