WIND ?= $(if $(wildcard ../bin/wind),../bin/wind,wind)
CFLAGS ?= -O2 -Wall -Wextra

.PHONY: all check clean
all: wind-sys

check:
	$(WIND) check main.wnd

wind-sys: $(wildcard *.wnd bindings/*.windbind native/*.h) .build/libwind_sys.a
	cd .build && CPATH="$(CURDIR)/native" LIBRARY_PATH="$(CURDIR)/.build" $(if $(findstring /,$(WIND)),$(abspath $(WIND)),$(WIND)) build --cc ../link.sh ../main.wnd
	mv .build/app $@

.build/libwind_sys.a: .build/wind_sys.o
	$(AR) rcs $@ $^

.build/wind_sys.o: native/wind_sys.c native/wind_sys.h
	@mkdir -p .build
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf .build wind-sys
