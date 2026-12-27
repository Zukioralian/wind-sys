WIND ?= $(if $(wildcard ../bin/wind),../bin/wind,wind)
WNDPKG ?= $(if $(wildcard ../bin/wndpkg),../bin/wndpkg,wndpkg)
CFLAGS ?= -O2 -Wall -Wextra

.PHONY: all package check clean
all: wind-sys

package: .build/package/wind.toml

.build/package/wind.toml: bindings/wind.toml.in .build/libwind_sys.a native/wind_sys.h
	mkdir -p .build/package/include .build/package/lib
	cp native/wind_sys.h .build/package/include/
	cp .build/libwind_sys.a .build/package/lib/
	sed "s/@SHA256@/$$(sha256sum .build/libwind_sys.a | cut -d' ' -f1)/" $< > $@

wind.lock: .build/package/wind.toml
	@mkdir -p .build/env
	# Keep wndpkg from resolving the previous lock in the parent project.
	@touch .build/env/wind.toml
	@rm -f .build/env/wind.lock
	cd .build/env && $(if $(findstring /,$(WNDPKG)),$(abspath $(WNDPKG)),$(WNDPKG)) install --offline --local ../package
	mv .build/env/wind.lock $@

check: wind.lock
	$(WIND) check main.wnd

wind-sys: $(wildcard *.wnd) wind.lock
	cd .build && $(if $(findstring /,$(WIND)),$(abspath $(WIND)),$(WIND)) build ../main.wnd
	mv .build/app $@

.build/libwind_sys.a: .build/wind_sys.o
	$(AR) rcs $@ $^

.build/wind_sys.o: native/wind_sys.c native/wind_sys.h
	@mkdir -p .build
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf .build wind.lock wind.lock.guard wind-sys
