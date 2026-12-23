PYTHON ?= python3
CC ?= cc
PREFIX ?= /usr/local
DESTDIR ?=
APPLY ?=
ALLOW_DIRTY ?=
BACKUP ?=
DISABLE_FLAGS = $(if $(APPLY),--apply) $(if $(ALLOW_DIRTY),--allow-dirty-config-edit) $(if $(BACKUP),--backup)

.DEFAULT_GOAL := all
.PHONY: all build generate options config init-config disable-cuda disable-x11 disable-alsa clean install uninstall check test-stress test-edge-cases test-time test-status test-all bench-blocks bench-contract typecheck coverage safety asan-ubsan

all:
	$(PYTHON) build.py all --cc $(CC)

build:
	$(PYTHON) build.py build --cc $(CC)

generate:
	$(PYTHON) build.py generate --cc $(CC)

options:
	$(PYTHON) build.py options --cc $(CC)

config:
	$(PYTHON) build.py config

init-config:
	$(PYTHON) build.py init-config

disable-cuda:
	$(PYTHON) build.py disable-cuda $(DISABLE_FLAGS)

disable-x11:
	$(PYTHON) build.py disable-x11 $(DISABLE_FLAGS)

disable-alsa:
	$(PYTHON) build.py disable-alsa $(DISABLE_FLAGS)

clean:
	$(PYTHON) build.py clean

install:
	$(PYTHON) build.py install --cc $(CC) --destdir "$(DESTDIR)" --prefix "$(PREFIX)"

uninstall:
	$(PYTHON) build.py uninstall --destdir "$(DESTDIR)" --prefix "$(PREFIX)"

check:
	$(PYTHON) build.py check --cc $(CC)

test-stress:
	$(PYTHON) build.py test-stress --cc $(CC)

test-edge-cases:
	$(PYTHON) build.py test-edge-cases --cc $(CC)

test-time:
	$(PYTHON) build.py test-time --cc $(CC)

test-status:
	$(PYTHON) build.py test-status --cc $(CC)

test-all:
	$(PYTHON) build.py test-all --cc $(CC)

bench-blocks:
	$(PYTHON) build.py bench-blocks --cc $(CC)

bench-contract:
	$(PYTHON) build.py bench-contract --cc $(CC)

typecheck:
	$(PYTHON) build.py typecheck

coverage:
	$(PYTHON) build.py coverage --cc $(CC)

safety:
	$(PYTHON) build.py safety --cc $(CC)

asan-ubsan:
	$(PYTHON) build.py asan-ubsan --cc $(CC)

%:
	$(PYTHON) build.py build --cc $(CC) $@
