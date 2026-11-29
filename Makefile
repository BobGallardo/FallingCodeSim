# Build FallingCodeSim.
# Needs the rpi-rgb-led-matrix library built in RGB_LIB_DISTRIBUTION.
RGB_LIB_DISTRIBUTION ?= $(HOME)/rpi-rgb-led-matrix
RGB_LIBDIR = $(RGB_LIB_DISTRIBUTION)/lib

CXX ?= g++
CXXFLAGS ?= -O3 -Wall -Wextra
CXXFLAGS += -std=c++17 -Iinclude -isystem $(RGB_LIB_DISTRIBUTION)/include
LDLIBS = -L$(RGB_LIBDIR) -lrgbmatrix -lrt -lm -lpthread

PREFIX ?= /usr/local

all: falling-code

falling-code: falling-code.cpp web.cpp web.h preview.h colors.h
	$(CXX) $(CXXFLAGS) falling-code.cpp web.cpp -o $@ $(LDLIBS)

install: falling-code
	install -m 755 falling-code $(PREFIX)/bin/falling-code
	install -m 755 falling-code-colors $(PREFIX)/bin/falling-code-colors

clean:
	rm -f falling-code

.PHONY: all install clean
