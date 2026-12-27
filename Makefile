DESKTOP_APP  ?= mmdvm-display_desktop
REMOTE_APP   ?= mmdvm-display_remote
BUILD_DIR    ?= .
CXX          ?= g++
SDL2_DIR     ?=
BUILD        ?= release
ENABLE_LTO   ?= 1
STRIP_RELEASE ?= 1

EXE_EXT :=

ifeq ($(OS),Windows_NT)
  EXE_EXT := .exe

  ifeq ($(strip $(SDL2_DIR)),)
    ifneq ($(findstring i686,$(notdir $(CXX))),)
      SDL2_DIR := 
    else
      SDL2_DIR := 
    endif
  endif

  ifneq ($(findstring sh,$(notdir $(SHELL))),)
    NULLDEV = /dev/null
    MKDIR_P = mkdir -p "$(BUILD_DIR)"
    RM_F = rm -f
    RUN_PREFIX = ./
  else
    NULLDEV = NUL
    MKDIR_P = if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"
    RM_F = del /Q
    RUN_PREFIX =
  endif

  SDL2_CFLAGS ?= -I$(SDL2_DIR)/include -DSDL_MAIN_HANDLED
  SDL2_LIBS   ?= -L$(SDL2_DIR)/lib -lSDL2
  ZLIB_CFLAGS ?=
  ZLIB_LIBS   ?= -lz
  DESKTOP_NET_LIBS ?= -lwininet -lws2_32
  REMOTE_PLATFORM_LIBS ?= -lws2_32 -lgdi32 -luser32 -lgdiplus -lole32
  REMOTE_USE_OPENCV ?= 0
  OPENCV_ROOT ?= 
  OPENCV_VERSION_SUFFIX ?= 410
  OPENCV_CFLAGS ?= -I$(OPENCV_ROOT)/include
  OPENCV_LIBS ?= -L$(OPENCV_ROOT)/lib -lopencv_imgcodecs$(OPENCV_VERSION_SUFFIX) -lopencv_imgproc$(OPENCV_VERSION_SUFFIX) -lopencv_core$(OPENCV_VERSION_SUFFIX)

  MINGW_REMOTE_CRT_SHIM ?= 1
else
  NULLDEV = /dev/null
  SDL2_PREFIX ?= $(shell pkg-config --variable=prefix sdl2 2>$(NULLDEV) || sdl2-config --prefix 2>$(NULLDEV) || echo /usr)
  SDL2_CFLAGS ?= -I$(SDL2_PREFIX)/include -DSDL_MAIN_HANDLED $(shell pkg-config --cflags-only-other sdl2 2>$(NULLDEV))
  SDL2_LIBS   ?= $(shell pkg-config --libs sdl2 2>$(NULLDEV) || sdl2-config --libs 2>$(NULLDEV) || echo -lSDL2)
  ZLIB_CFLAGS ?= $(shell pkg-config --cflags zlib 2>$(NULLDEV))
  ZLIB_LIBS   ?= $(shell pkg-config --libs zlib 2>$(NULLDEV) || echo -lz)
  DESKTOP_NET_LIBS ?=
  REMOTE_PLATFORM_LIBS ?= -lX11 -lXinerama -pthread
  REMOTE_USE_OPENCV ?= 1

  MKDIR_P = mkdir -p "$(BUILD_DIR)"
  RM_F = rm -f
  RUN_PREFIX = ./
endif

ifndef OPENCV_CFLAGS
OPENCV_CFLAGS := $(shell pkg-config --cflags opencv4 2>$(NULLDEV) || pkg-config --cflags opencv 2>$(NULLDEV))
endif
ifndef OPENCV_LIBS
OPENCV_LIBS := $(shell pkg-config --libs opencv4 2>$(NULLDEV) || pkg-config --libs opencv 2>$(NULLDEV) || echo -lopencv_imgcodecs -lopencv_imgproc -lopencv_core)
endif

CXXFLAGS ?=
CPPFLAGS ?=
LDFLAGS  ?=
LDLIBS   ?=

COMMON_CXXFLAGS := -std=gnu++17 -Wall -Wextra -fno-strict-aliasing
PROFILE_CXXFLAGS :=
PROFILE_LDFLAGS :=

ifeq ($(BUILD),debug)
  PROFILE_CXXFLAGS += -O0 -g3
else ifeq ($(BUILD),release)
  PROFILE_CXXFLAGS += -Os -DNDEBUG -ffunction-sections -fdata-sections -fno-ident
  PROFILE_LDFLAGS  += -Wl,--gc-sections

  ifeq ($(OS),Windows_NT)
      PROFILE_CXXFLAGS +=
      PROFILE_LDFLAGS  += -mwindows
  else
    ifneq ($(ENABLE_LTO),0)
      PROFILE_CXXFLAGS += -flto
      PROFILE_LDFLAGS  += -flto
    endif
  endif

  ifeq ($(OS),Windows_NT)
    ifneq ($(STRIP_RELEASE),0)
      PROFILE_LDFLAGS += -Wl,--strip-all
    endif
  endif
else
  $(error Unknown BUILD='$(BUILD)'. Use BUILD=release or BUILD=debug)
endif

DESKTOP_TARGET := $(BUILD_DIR)/$(DESKTOP_APP)$(EXE_EXT)
REMOTE_TARGET  := $(BUILD_DIR)/$(REMOTE_APP)$(EXE_EXT)
MAKEFILE_SELF  := $(lastword $(MAKEFILE_LIST))

DESKTOP_THREAD_FLAGS ?= -pthread
DESKTOP_CPPFLAGS := $(CPPFLAGS) -DUSE_DESKTOP -I. $(SDL2_CFLAGS) $(ZLIB_CFLAGS) $(DESKTOP_THREAD_FLAGS)
DESKTOP_LDLIBS   := $(LDLIBS) $(SDL2_LIBS) $(DESKTOP_NET_LIBS) $(ZLIB_LIBS) $(DESKTOP_THREAD_FLAGS)

ifneq ($(OS),Windows_NT)
  ifeq ($(shell pkg-config --atleast-version=7.77.0 libcurl && echo yes),yes)
    DESKTOP_CPPFLAGS += -DPISTAR_USE_CURL $(shell pkg-config --cflags libcurl)
    DESKTOP_LDLIBS += $(shell pkg-config --libs libcurl)
  endif
endif

REMOTE_CPPFLAGS  := $(CPPFLAGS) -I.
REMOTE_LDLIBS    := $(LDLIBS) $(REMOTE_PLATFORM_LIBS)
ifneq ($(REMOTE_USE_OPENCV),0)
  REMOTE_CPPFLAGS += $(OPENCV_CFLAGS) -DMMDVM_REMOTE_USE_OPENCV=1
  REMOTE_LDLIBS   += $(OPENCV_LIBS)
endif
ifeq ($(OS),Windows_NT)
  ifeq ($(MINGW_REMOTE_CRT_SHIM),1)
    REMOTE_CPPFLAGS += -DMMDVM_REMOTE_MINGW_CRT_SHIM=1
  endif
endif

.PHONY: all desktop remote release release-desktop release-remote \
        debug debug-desktop debug-remote run run-remote clean print-config

all: desktop remote

desktop: $(DESKTOP_TARGET)

remote: $(REMOTE_TARGET)

release:
	$(MAKE) BUILD=release all

release-desktop:
	$(MAKE) BUILD=release desktop

release-remote:
	$(MAKE) BUILD=release remote

debug:
	$(MAKE) BUILD=debug all

debug-desktop:
	$(MAKE) BUILD=debug desktop

debug-remote:
	$(MAKE) BUILD=debug remote

$(DESKTOP_TARGET): desktop.cpp mmdvm-display/mmdvm-display.ino mmdvm-display/PiStarOS.h mmdvm-display/PiStarAdmin.h mmdvm-display/DashboardJson.h mmdvm-display/SvxlinkDL3EL.h mmdvm-display/SvxlinkDC9VQ.h mmdvm-display/DashboardActions.h desktop.h desktop_json.h $(MAKEFILE_SELF) | $(BUILD_DIR)
	$(CXX) $(DESKTOP_CPPFLAGS) $(COMMON_CXXFLAGS) $(PROFILE_CXXFLAGS) $(CXXFLAGS) $< -o $@ $(PROFILE_LDFLAGS) $(LDFLAGS) $(DESKTOP_LDLIBS)

$(REMOTE_TARGET): desktop_remote.cpp $(MAKEFILE_SELF) | $(BUILD_DIR)
	$(CXX) $(REMOTE_CPPFLAGS) $(COMMON_CXXFLAGS) $(PROFILE_CXXFLAGS) $(CXXFLAGS) $< -o $@ $(PROFILE_LDFLAGS) $(LDFLAGS) $(REMOTE_LDLIBS)

$(BUILD_DIR):
	$(MKDIR_P)

run: desktop
	@echo Running $(RUN_PREFIX)$(DESKTOP_TARGET)
	$(RUN_PREFIX)$(DESKTOP_TARGET)

run-remote: remote
	@echo Running $(RUN_PREFIX)$(REMOTE_TARGET)
	$(RUN_PREFIX)$(REMOTE_TARGET)

print-config:
	@echo BUILD=$(BUILD)
	@echo ENABLE_LTO=$(ENABLE_LTO)
	@echo STRIP_RELEASE=$(STRIP_RELEASE)
	@echo DESKTOP_APP=$(DESKTOP_APP)
	@echo REMOTE_APP=$(REMOTE_APP)
	@echo BUILD_DIR=$(BUILD_DIR)
	@echo DESKTOP_TARGET=$(DESKTOP_TARGET)
	@echo REMOTE_TARGET=$(REMOTE_TARGET)
	@echo CXX=$(CXX)
	@echo COMMON_CXXFLAGS=$(COMMON_CXXFLAGS)
	@echo PROFILE_CXXFLAGS=$(PROFILE_CXXFLAGS)
	@echo CXXFLAGS=$(CXXFLAGS)
	@echo CPPFLAGS=$(CPPFLAGS)
	@echo PROFILE_LDFLAGS=$(PROFILE_LDFLAGS)
	@echo LDFLAGS=$(LDFLAGS)
	@echo SDL2_DIR=$(SDL2_DIR)
	@echo SDL2_CFLAGS=$(SDL2_CFLAGS)
	@echo SDL2_LIBS=$(SDL2_LIBS)
	@echo ZLIB_CFLAGS=$(ZLIB_CFLAGS)
	@echo ZLIB_LIBS=$(ZLIB_LIBS)
	@echo OPENCV_CFLAGS=$(OPENCV_CFLAGS)
	@echo OPENCV_LIBS=$(OPENCV_LIBS)
	@echo DESKTOP_NET_LIBS=$(DESKTOP_NET_LIBS)
	@echo DESKTOP_THREAD_FLAGS=$(DESKTOP_THREAD_FLAGS)
	@echo REMOTE_PLATFORM_LIBS=$(REMOTE_PLATFORM_LIBS)
	@echo MINGW_REMOTE_CRT_SHIM=$(MINGW_REMOTE_CRT_SHIM)
	@echo REMOTE_USE_OPENCV=$(REMOTE_USE_OPENCV)

clean:
	$(RM_F) "$(DESKTOP_TARGET)" "$(REMOTE_TARGET)"
