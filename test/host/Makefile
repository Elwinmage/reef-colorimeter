# Host tests of everything that does not need the hardware:
#   make -C test/host
# test_core: colour reading, reaction timers, buttons and screen
# test_engine: station, calibration and measurement on a simulated chamber;
#              the answer of Home Assistant (trend, proposed doses)
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined
CORE := ../../esphome/components/reef_colorimeter
SRC := $(addprefix $(CORE)/,color.cpp image.cpp drift.cpp scale.cpp analysis.cpp zipread.cpp timers.cpp ui.cpp relay.cpp)
RC := $(addprefix $(CORE)/,rc_store.cpp rc_catalog.cpp rc_archive.cpp rc_engine.cpp rc_advice.cpp)
DATA := $(abspath data)

# Single-header libraries used by the tests only, fetched once
TP := third_party
STB := https://raw.githubusercontent.com/nothings/stb/21866938dc8288aec83f31bb02e655a0d3847cd7
AJ := https://github.com/bblanchon/ArduinoJson/releases/download/v7.4.3/ArduinoJson-v7.4.3.h

run: test_core test_engine
	./test_core
	./test_engine

test_core: test_core.cpp $(SRC) $(wildcard $(CORE)/*.h) minitest.h
	$(CXX) $(CXXFLAGS) -I$(CORE) -DDATA_DIR='"$(DATA)"' test_core.cpp $(SRC) -lz -o $@

test_engine: test_engine.cpp platform_host.cpp platform_host.h $(SRC) $(RC) $(wildcard $(CORE)/*.h) minitest.h \
		$(TP)/ArduinoJson.h $(TP)/stb_image.h $(TP)/stb_image_write.h
	$(CXX) $(CXXFLAGS) -Wno-missing-field-initializers -Wno-maybe-uninitialized -I$(CORE) -isystem $(TP) -I. \
		test_engine.cpp platform_host.cpp $(SRC) $(RC) -lz -o $@

$(TP)/ArduinoJson.h:
	mkdir -p $(TP) && curl -fsSL -o $@ $(AJ)

$(TP)/stb_image.h $(TP)/stb_image_write.h:
	mkdir -p $(TP) && curl -fsSL -o $@ $(STB)/$(notdir $@)

clean:
	rm -f test_core test_engine

.PHONY: run clean
