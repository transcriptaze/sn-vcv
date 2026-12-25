	.DEFAULT_GOAL = build

RACK_DIR ?= ../../tools/Rack-SDK
PWD := ${CURDIR}

FLAGS +=
CFLAGS +=
CXXFLAGS +=
LDFLAGS +=

SOURCES  += $(wildcard src/*.cpp src/antialias/*.cpp src/dc-blocking/*.cpp src/widgets/*.cpp src/piano/*.cpp)
INCLUDES += $(wildcard src/*.hpp src/antialias/*.hpp src/dc-blocking/*.hpp src/widgets/*.hpp src/piano/*.hpp src/piano/coopiano/*.hpp)

DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += $(wildcard presets)


BIN = "/Applications/VCV Rack 2 Free.app/Contents/MacOS/Rack"

format: 
	clang-format -i $(SOURCES) -i $(INCLUDES)

# FLAGS += -std=c++17
include $(RACK_DIR)/plugin.mk
# CXXFLAGS := $(filter-out -std=c++11,$(CXXFLAGS))

build: format dist

run: format install
	/Applications/VCV\ Rack\ 2\ Free.app/Contents/MacOS/Rack

headless: format install
	/Applications/VCV\ Rack\ 2\ Free.app/Contents/MacOS/Rack --headless

debug: build
	mkdir -p workdir/sn/plugins-mac-arm64
	cp -r dist/*.vcvplugin ./workdir/debug/plugins-mac-arm64
	$(BIN) --user ~/Development/sn/sn-vcv/workdir/debug

sn: build
	mkdir -p workdir/sn/plugins-mac-arm64
	cp -r dist/*.vcvplugin ./workdir/sn/plugins-mac-arm64
	$(BIN) --user ~/Development/sn/sn-vcv/workdir/sn

sn-piano: build
	echo ">>> $(PWD)"
	mkdir -p workdir/sn-piano/plugins-mac-arm64
	cp -r dist/*.vcvplugin ./workdir/sn-piano/plugins-mac-arm64
	$(BIN) --user $(PWD)/workdir/sn-piano

sn-piano-headless: build
	echo ">>> $(PWD)"
	mkdir -p workdir/sn-piano/plugins-mac-arm64
	cp -r dist/*.vcvplugin ./workdir/sn-piano/plugins-mac-arm64
	$(BIN) --headless --user $(PWD)/workdir/sn-piano

tail:
	tail -f workdir/sn/log.txt | grep sn-vcv
