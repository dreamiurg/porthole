# porthole: shared entry points for every app under apps/.
#
#   make check                  lint + fast tests for every app (what pre-commit runs)
#   make ci                     everything CI runs, minus firmware builds
#   make firmware APP=porthole  build one app's firmware
#   make flash APP=porthole [PORT=/dev/ttyUSB0]    build and flash it
#   make monitor [APP=...] [PORT=...]               serial console, 115200 baud
#
# Each app provides the same targets in its own Makefile (see docs/new-app.md).

APPS := $(notdir $(patsubst %/Makefile,%,$(wildcard apps/*/Makefile)))
# Biscuit's art sources (tools/art/*art*.js) came over as-is from the legacy app; their output is pinned pixel-exact by
# generated/manifest.json, so they are data-like drawing lists, gated by that oracle instead of by lizard.
LIZARD_ARGS := -C 15 -L 60 -a 5 -w -W whitelizard.txt \
	-x '*/generated/*' -x '*/node_modules/*' -x '*/.pio/*' -x '*/build/*' -x '*/sprites.h' -x '*/content*.h' \
	-x '*/biscuit/tools/art/*art*.js' -x 'apps/porthole/firmware/vendor/rgb/*' \
	-x 'apps/porthole/host/vendor/*'

.PHONY: help check ci test lint coverage complexity firmware flash monitor hooks apps

help:
	@sed -n '2,9p' Makefile | sed 's/^# \{0,1\}//'
	@echo "apps: $(APPS)"

apps:
	@echo $(APPS)

check lint test coverage ci:
	@set -e; for app in $(APPS); do echo "==> $$app: make $@"; $(MAKE) --no-print-directory -C apps/$$app $@; done

complexity:
	lizard $(LIZARD_ARGS) accessories apps platform tools .claude/skills

define need_app
	@test -n "$(APP)" || { echo "usage: make $@ APP=<one of: $(APPS)>"; exit 2; }
	@test -f apps/$(APP)/Makefile || { echo "unknown app '$(APP)'; apps: $(APPS)"; exit 2; }
endef

firmware flash:
	$(need_app)
	$(MAKE) --no-print-directory -C apps/$(APP) $@ PORT=$(PORT)

monitor:
	pio device monitor -b 115200 $(if $(PORT),-p $(PORT))

hooks:
	pre-commit install --hook-type pre-commit --hook-type pre-push
