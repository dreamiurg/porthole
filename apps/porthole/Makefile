# Porthole: the device firmware, with Pets Club as its first game. Host simulator, pet self-test,
# checks and coverage; firmware through PlatformIO.
# The monorepo's root Makefile and CI call these as `make -C apps/porthole <target>`:
#   lint check test coverage ci firmware flash flash-release monitor   (plus sim snap snap-asan playtest same chaos art webemu web clean)
# CXX is make's default (g++; Apple clang on macOS) unless you pass one.
# os/ is the shared runtime (renderer, input, palette, widgets, the App contract); shell/ is the profile picker and
# launcher; games/<name>/ compile against os/api/ only. Every directory under games/ is built in: a game includes its own
# headers by bare name (same directory), hosts and tests by path (games/pets-club/game.h), hence -I. and, for the
# public headers a game's own header names, -Ios/api.
INCLUDES := -Ios -Ios/api -Ishell -I. -isystem host/vendor
# The games and add-ons. Each reaches the runtime only through os/api/ and AppEnter::svc: it compiles in every host build
# with nothing but os/api/ and its own folder on the include path (GAME_INCLUDES below), and `make lint` holds it to that
# (tools/boundary.py --strict).
GAMES := $(patsubst %/,%,$(sort $(dir $(wildcard addons/*/*.cpp games/*/*.cpp))))
# Warnings are errors in every host build: sim, snap, snap-asan, the tests and the coverage objects.
WARNINGS := -Wall -Wextra -Werror -Wno-unused-parameter -Wno-missing-field-initializers
# -ffp-contract=off: Apple clang fuses a*b+c into one FMA by default, gcc on x86 does not, so the same seeded match
# came out differently in the hook and in CI. Every host build (the coverage objects too) computes plain IEEE floats.
FP := -ffp-contract=off
# -std=c++2b: the language the firmware is built in (the Arduino core passes -std=gnu++2b), so the host tests vouch for
# the same C++ the board runs. Strict, without the GNU extensions only the IDF's own headers need.
CXXFLAGS ?= -std=c++2b -O1 -g
# -UNDEBUG: the host tests are assert()s (host/check.h refuses to compile without them), so an NDEBUG in the
# environment's CXXFLAGS does not turn them off. HOST_FLAGS goes into the coverage build too.
# -funsigned-char: plain char is unsigned on the board (Xtensa) and signed on x86 and on a Mac, so a `c < 0`, a char
# used as an index or a char widened to int would behave one way here and another on the board.
HOST_FLAGS = $(FP) -funsigned-char $(WARNINGS) $(INCLUDES) -DHOST_BUILD -UNDEBUG
CXXFLAGS += $(HOST_FLAGS)
ASAN := -fsanitize=address,undefined -fno-omit-frame-pointer
# snap-asan keeps -Wmaybe-uninitialized fatal too: under -fsanitize=bounds, gcc 13.3/14.2 flag `(this->*TABLE[i])()`
# with it, and on aarch64 that call really is miscompiled (screens stuck, issue #22). Bind the entry to a local first.
# Python warnings are errors too: -W error raises them, and the wrapper fails on the ones Python can only print
# (a ResourceWarning from a finalizer). Our scripts only; PlatformIO and gcovr run their own interpreters.
PY := ../../tools/fail-on-warning.sh '[A-Za-z]+Warning: ' python3 -W error
# Biscuit's art generator is Node (22, pinned in /.tool-versions: a Node built on another zlib packs the art to different
# bytes and fails --check; no npm packages), a dev-machine tool: lint skips it, loudly, where node is missing.
NODE_ART := games/biscuit/tools/art/export-assets.mjs
OS_SRC := $(wildcard os/*.cpp os/api/*.cpp)   # the shared runtime: os/api/ is what games may use, the rest its internals
SRC := $(OS_SRC) $(wildcard shell/*.cpp) $(wildcard games/*/*.cpp) $(wildcard addons/*/*.cpp)
# Host self-checks: every host/test_<name>.cpp, linked with test_<name>_SRC. A new test is its file plus that one line.
# Each is its own target (build/host/test_<name>, run by run-test_<name>), so make -j and -k work on them.
TESTS := $(notdir $(basename $(wildcard host/test_*.cpp)))
test_toytown_SRC :=
test_toytown_ui_SRC := $(OS_SRC) $(wildcard games/toy-town-life/*.cpp)
test_pet_SRC := $(OS_SRC) $(wildcard games/pets-club/*.cpp)
test_pets_learn_SRC := $(OS_SRC) games/pets-club/pet.cpp
test_pets_uk_SRC := $(OS_SRC) games/pets-club/pet.cpp
test_parrot_SRC := $(OS_SRC) games/pets-club/parrot.cpp
test_pets_books_SRC := $(OS_SRC) games/pets-club/pet.cpp
test_shell_SRC := $(OS_SRC) $(wildcard shell/*.cpp) games/pets-club/pet.cpp
# games/biscuit/pet.h is header-only: test_biscuit links nothing else
test_biscuit_SRC :=
test_update_gate_SRC :=
test_display_frames_SRC :=
test_touch_hold_SRC :=
test_handheld_SRC := games/tilt-fc/match.cpp
test_crumb_SRC :=
test_update_picture_SRC := $(OS_SRC)
test_biscuit_home_SRC := $(OS_SRC) $(wildcard games/biscuit/*.cpp)
test_biscuit_content_SRC := $(OS_SRC) games/biscuit/personalize.cpp games/biscuit/art.cpp
test_packed_image_SRC := $(OS_SRC)
test_gfx565_SRC := $(OS_SRC)
test_primitives_SRC := $(OS_SRC)
test_app_contract_SRC := $(SRC)
test_kingdom_ui_SRC := $(OS_SRC) $(wildcard games/living-kingdom/*.cpp)
test_kingdom_art_SRC := os/api/gfx565.cpp os/api/packed_image.cpp
test_kingdom_content_SRC := $(OS_SRC) $(wildcard games/living-kingdom/*.cpp)
test_kingdom_shell_SRC := $(OS_SRC) $(wildcard shell/*.cpp) $(wildcard games/living-kingdom/*.cpp) games/pets-club/pet.cpp
test_kingdom_reader_SRC := $(OS_SRC) games/living-kingdom/reader.cpp
test_marble_SRC := $(OS_SRC) $(wildcard games/marble-kick/*.cpp)
test_marble_bot_SRC := $(test_marble_SRC)
# os/api/tilt.h is header-only
test_timezone_SRC := os/timezone.cpp
test_clock_SRC := os/timezone.cpp
test_tilt_SRC :=
test_facedown_SRC :=
test_usb_host_SRC :=
test_steer_SRC :=
test_howto_SRC := $(OS_SRC) shell/teach.cpp shell/profiles.cpp shell/migrate.cpp games/pets-club/pet.cpp
test_rimshot_SRC := $(OS_SRC) $(wildcard games/rimshot/*.cpp)
# os/battery.h is header-only
test_battery_SRC :=
test_nvs_budget_SRC := games/living-kingdom/engine.cpp games/living-kingdom/content.cpp
test_crc32_SRC :=
test_skills_SRC :=
test_pumpkin_SRC := $(OS_SRC) $(wildcard games/pumpkin-hide-seek/*.cpp)
test_radar_feed_SRC :=
test_body_SRC :=
test_lookups_SRC := os/timezone.cpp
test_radar_SRC := $(OS_SRC) $(wildcard games/plane-radar/*.cpp)
test_spools_SRC := $(OS_SRC)
test_starfighter_SRC := $(OS_SRC) $(wildcard games/starfighter/*.cpp)
test_starfighter_rules_SRC := games/starfighter/rules.cpp
test_tangle_SRC := $(OS_SRC) $(wildcard games/tangle/*.cpp)
test_tangle_together_SRC := $(test_tangle_SRC)
test_chaos_tangle_SRC := $(test_tangle_SRC)
test_racing_SRC := $(OS_SRC) $(wildcard games/racing/*.cpp)
test_racing_rules_SRC := games/racing/race.cpp games/racing/track.cpp
test_racing_together_SRC := $(OS_SRC) $(wildcard games/racing/*.cpp)
test_chaos_rally_SRC := $(OS_SRC) $(wildcard games/racing/*.cpp)
test_kingdom_SRC := games/living-kingdom/engine.cpp games/living-kingdom/content.cpp
test_tiltfc_SRC := $(OS_SRC) $(wildcard games/tilt-fc/*.cpp)
test_sand_jar_SRC := $(OS_SRC) $(wildcard games/sand-jar/*.cpp)
test_kaleidoscope_SRC := $(OS_SRC) $(wildcard games/kaleidoscope/*.cpp)
test_invisible_life_SRC := $(OS_SRC) $(wildcard games/invisible-life/*.cpp)
test_times_cards_SRC := $(OS_SRC) $(wildcard games/times-cards/*.cpp)
test_kiwi_SRC := $(OS_SRC) $(wildcard games/kiwi/*.cpp)
test_windup_SRC := $(OS_SRC) $(wildcard games/windup/*.cpp)
test_whereabouts_SRC := $(OS_SRC) $(wildcard games/whereabouts/*.cpp)
test_whereabouts_play_SRC := $(test_whereabouts_SRC)
test_fifty_SRC := games/fifty/rules.cpp
test_fifty_play_SRC := $(OS_SRC) $(wildcard games/fifty/*.cpp)
test_lemon_market_SRC :=
test_lemon_visitors_SRC :=
test_lemon_live_SRC :=
test_goldwake_SRC := games/goldwake/voyage.cpp
test_lemon_SRC :=
test_lemon_ui_SRC := $(OS_SRC) $(wildcard games/lemon-lane/*.cpp)
test_earth_fine_SRC := os/api/earth.cpp os/api/ground.cpp os/api/gfx565.cpp
test_telemetry_SRC := os/telemetry.cpp os/telemetry_log.cpp
test_trip_stats_SRC := $(OS_SRC)
test_island_install_SRC := os/island_install.cpp os/asset_pack.cpp os/asset_reader.cpp
test_asset_reader_SRC := $(OS_SRC)
test_asset_pack_SRC := os/asset_pack.cpp
test_island_SRC := $(OS_SRC) $(wildcard games/one-more-night/*.cpp)
test_island_globe_SRC := $(OS_SRC) games/one-more-night/globe.cpp games/one-more-night/north_map.cpp
test_island_weather_SRC := $(OS_SRC) games/one-more-night/north_weather.cpp
test_island_puzzles_SRC := $(OS_SRC) games/one-more-night/puzzles.cpp
test_services_SRC := $(OS_SRC)
test_party_SRC := os/api/party.cpp
test_dawn_SRC := $(OS_SRC) $(wildcard games/dawn/*.cpp)
test_chaos_dawn_SRC := $(test_dawn_SRC)
test_dawn_world_SRC := games/dawn/world.cpp
test_lines_SRC := os/lines_writer.cpp os/llm.cpp
test_chaos_party_SRC := os/api/party.cpp
test_chaos_imu_SRC := $(OS_SRC) $(foreach g,marble-kick tilt-fc pumpkin-hide-seek starfighter racing sand-jar invisible-life rimshot tangle,$(wildcard games/$(g)/*.cpp))
test_saves_SRC := $(SRC)
test_chaos_power_SRC := $(SRC)
test_chaos_time_SRC := $(SRC)
test_fuzz_SRC := $(SRC)
test_chaos_sleep_SRC := $(SRC)
SDL_CFLAGS := $(shell sdl2-config --cflags 2>/dev/null)
SDL_LIBS := $(shell sdl2-config --libs 2>/dev/null)
# Native firmware uses ROM miniz; host builds use the system zlib decoder.
HOST_LIBS := -lz
BUILD := build/host
COV := build/coverage
FUZZ := build/fuzz
# Every flavor's objects: plain, sanitizers, coverage, fuzz.
OBJ_DIRS := $(BUILD)/obj $(BUILD)/asan $(COV)/obj $(FUZZ)/obj
KIWI_H := llm/generated/kiwi.h   # Kiwi's model for os/lines_writer.cpp, written by llm/embed.py (below, after clean)

# Every source compiles once per flavor into an object that mirrors the source tree (two games both have a pet.cpp):
# build/host/obj (the sims and the tests), build/host/asan (snap-asan), build/coverage/obj (coverage). -MMD -MP
# dependency files make an edited header rebuild exactly what includes it, and a no-op build do nothing.
# The whole build runs in parallel by default (make 3.81 on macOS takes -j from here too); NPROC=1 for serial output.
NPROC ?= $(shell getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)
ifeq ($(filter clean,$(MAKECMDGOALS)),)  # `make clean test` must not delete build/ while it compiles
MAKEFLAGS += -j$(NPROC)
endif
objs = $(addprefix $(1)/,$(2:.cpp=.o))
# Objects depend on this Makefile too: a changed flag (a new warning) must recompile what was already built.
compile = mkdir -p $(@D) && $(CXX) $(1) -MMD -MP -c $< -o $@
$(BUILD)/obj/%.o: %.cpp Makefile
	$(call compile,$(CXXFLAGS))
$(BUILD)/asan/%.o: %.cpp Makefile
	$(call compile,$(CXXFLAGS) $(ASAN))
# GAME_INCLUDES: a game's own include path, in each flavor's objects.
define GAME_INCLUDES
$(foreach d,$(OBJ_DIRS),$(d)/$(1)/%.o): INCLUDES := -Ios/api -I$(1)
$(BUILD)/lib$(subst /,_,$(1)).a: $(call objs,$(BUILD)/obj,$(wildcard $(1)/*.cpp))
	rm -f $$@ && $(AR) rcs $$@ $$^
endef
$(foreach g,$(GAMES),$(eval $(call GAME_INCLUDES,$(g))))
GAME_LIBS := $(foreach g,$(GAMES),$(BUILD)/lib$(subst /,_,$(g)).a)
# HAVE_SDL only changes host/sim.cpp: the windowed sim shares every other object with snap.
$(BUILD)/sdl/host/sim.o: host/sim.cpp Makefile
	$(call compile,$(CXXFLAGS) $(SDL_CFLAGS) -DHAVE_SDL)

all: sim test

$(BUILD)/sim: $(call objs,$(BUILD)/obj,$(SRC)) $(BUILD)/sdl/host/sim.o
	$(CXX) $^ -o $@ $(SDL_LIBS) $(HOST_LIBS)
$(BUILD)/snap: $(call objs,$(BUILD)/obj,$(SRC) host/sim.cpp)
	$(CXX) $^ -o $@ $(HOST_LIBS)
# Same headless sim under AddressSanitizer + UBSan, for the chaos-monkey playtests.
$(BUILD)/snap-asan: $(call objs,$(BUILD)/asan,$(SRC) host/sim.cpp)
	$(CXX) $(ASAN) $^ -o $@ $(HOST_LIBS)
sim snap snap-asan: %: $(BUILD)/%

$(BUILD)/island_bench: $(call objs,$(BUILD)/obj,$(OS_SRC) host/island_bench.cpp)
	$(CXX) $^ -o $@ $(HOST_LIBS)

# The saves test once more under the sanitizers: a save's bad byte that reads past a table passes the plain build.
$(BUILD)/test_saves-asan: $(call objs,$(BUILD)/asan,$(SRC) host/test_saves.cpp)
	$(CXX) $(ASAN) $^ -o $@ $(HOST_LIBS)
run-test_saves-asan: $(BUILD)/test_saves-asan
	UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 $<

# Scripted playthroughs, UI audit and monkey runs (tests/playtests/*.txt); report in build/playtest/report.md.
playtest: snap snap-asan
	$(PY) tools/playtest.py

# Just the sanitizer monkeys: what ci adds to coverage, which already plays every other scenario.
playtest-monkey: snap-asan
	$(PY) tools/playtest.py monkey

# Every scenario once more with fingers that are not clean (host/touch_noise.h): the scripted flows through `shaky`
# (jitter and failed reads the board must absorb: every check still holds), the monkeys through `slips` (presses cut in
# two, a second finger, very quick and very long presses). The Chaos workflow runs it.
playtest-touch: snap snap-asan
	PLAYTEST_TOUCH=shaky PLAYTEST_TOUCH_MONKEY=slips PLAYTEST_OUT=build/playtest-touch $(PY) tools/playtest.py

# Nothing a player or a board could notice changed since BASE (default: where this branch left origin/main): the same
# frames, telemetry and saved bytes over every scenario and a monkey per game (tools/same.py). For a refactor.
same: snap
	$(PY) tools/same.py $(if $(BASE),--base '$(BASE)') $(SAME_FLAGS)

$(foreach t,$(TESTS),$(eval $(BUILD)/$(t): $(call objs,$(BUILD)/obj,$($(t)_SRC) host/$(t).cpp)))
$(BUILD)/test_%:
	$(CXX) $^ -o $@ $(HOST_LIBS)
# No .PHONY: make skips pattern rules for phony targets. Nothing creates a run-* file, so these always run.
run-%: $(BUILD)/%
	$<
# The clock sweep's fast set, then seeds that once cut a session short (a clock set back past the last play, a game
# left open over a break and then a reboot) or a rest (a clock set back during it), held strict. Seeds shift
# whenever the shell, a game or the harness changes; test_shell's breakInAGame, clockBackRefills, clockForwardKeepsSession and idleNotCounted hold the same rules for good.
run-test_chaos_time: $(BUILD)/test_chaos_time
	$<
	$< --seed 17 --profile ntp --strict
	$< --seed 30 --profile ntp --strict
	$< --seed 5 --profile rtc --strict
	$< --seed 408 --profile rtc --strict
	$< --seed 48182 --profile firstboot --strict
# Rally's fast set, then a board that woke after a race without it had begun and once waited on the grip page for
# good. test_racing_together's wokeToRaceWithoutMe holds the rule.
run-test_chaos_rally: $(BUILD)/test_chaos_rally
	$<
	$< --seed 16089638 --profile laggy
# Tangle's fast set, then rooms where a split once ended the match differently on one board (a guest alone for a burst
# of loss, a host lost for good with the others split, a round that waited for good on two boards done with it),
# held strict. Seeds shift whenever Tangle, the party or the harness changes; test_party's splitHeals holds the rule.
run-test_chaos_tangle: $(BUILD)/test_chaos_tangle
	$<
	$< --seed 1749 --profile bursty --strict
	$< --seed 174 --profile bursty --strict
	$< --seed 2874 --profile bursty --strict
test: $(TESTS:%=run-%) run-touch-sweep
# The touch sweep's fast set (host/sim.cpp --touch-sweep: the whole device behind host/touch_noise.h's fingers).
run-touch-sweep: $(BUILD)/snap
	$< --touch-sweep

# The same tests under AddressSanitizer + UBSan (ci): snap-asan's objects plus each test's own. The monkeys only reach
# what a finger can; the tests feed the save loaders, parsers and time math their edge cases directly. UBSan only
# prints by default, so halt_on_error makes its report fail the run. test_racing_rules stays out: thousands of
# simulated races take 85 s under ASan, and test_racing drives the same race.cpp and track.cpp here in 5.
ASAN_TESTS := $(filter-out test_racing_rules,$(TESTS))
$(foreach t,$(TESTS),$(eval $(BUILD)/asan/$(t): $(call objs,$(BUILD)/asan,$($(t)_SRC) host/$(t).cpp)))
$(BUILD)/asan/test_%:
	$(CXX) $(ASAN) $^ -o $@ $(HOST_LIBS)
asan-run-%: $(BUILD)/asan/%
	UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 $<
test-asan: $(ASAN_TESTS:%=asan-run-%)

# The chaos sweep (host/chaos.h): the games played together in seeded bad air, power cuts during saves (host/power.h:
# every save path through the real shell, the sys keys, telemetry's flash log), and the whole device behind fingers
# that are not clean (host/touch_noise.h, the sim's --touch-sweep), many more seeds than `make test`'s fast sets, every
# failing seed listed with the command that replays it. The Chaos workflow runs it (.github/workflows/chaos.yml).
#   make chaos SEEDS=1-20000            the radio sweeps over these seeds; CHAOS_ASAN=1 under the sanitizers
#   make chaos POWER_SEEDS=1-2000       test_chaos_power: a seed plays a device's whole life, ~10 air seeds' time
#   make chaos TIME_SEEDS=1-600         test_chaos_time (kids playing through clock jumps, zones, the uptime wrap) is
#                                       ~0.5 s a seed
#   build/host/test_chaos_rally --seed N --profile venue          replay one; CHAOS_TRACE=1 prints the room's end state
#   make chaos SEEDS=1-20000 IMU_SEEDS=1-2000   test_chaos_imu (the tilt games on a bad motion sensor) is ~40 ms a seed
#   make chaos TOUCH_SEEDS=1-5000       the touch sweep, ~40 ms a seed; replay: build/host/snap --touch-sweep --seed N
#                                       --profile ghosts (CHAOS_TRACE=1: its scene, the way out)
#   test_marble_bot (Marble Kick solved by a closed-loop bot) always sweeps its fixed gate set, MARBLE_SEEDS
# test_fuzz (host/fuzz.h) joins it: its seeded mutator over the parsers' corpus, any compiler. `make fuzz` is the
# coverage-guided half, below. test_chaos_sleep (sleep, wake and brown-out; host/test_chaos_sleep.cpp) sweeps SEEDS too.
# Each sweep is a target of its own, the long ones first. CI adds -k -O, so one that fails or runs long hides none of the
# others and each prints whole as it ends, and CHAOS_LIMIT="timeout --verbose 30m", which stops one that hangs.
CHAOS := test_chaos_power test_chaos_tangle test_chaos_time touch test_chaos_rally test_chaos_dawn test_chaos_party test_chaos_sleep test_chaos_imu test_fuzz test_marble_bot
SEEDS ?= 1-2000
POWER_SEEDS ?= 1-200
TIME_SEEDS ?= 1-200
IMU_SEEDS ?= 1-200
MARBLE_SEEDS ?= 1-150
TOUCH_SEEDS ?= 1-500
CHAOS_LIMIT ?=
chaos: $(CHAOS:%=chaos-run-%)
WINDOW = $(SEEDS)
chaos-run-test_chaos_power: WINDOW = $(POWER_SEEDS)
chaos-run-test_chaos_time: WINDOW = $(TIME_SEEDS)
chaos-run-test_chaos_imu: WINDOW = $(IMU_SEEDS)
chaos-run-test_marble_bot: WINDOW = $(MARBLE_SEEDS)
chaos-run-touch: WINDOW = $(TOUCH_SEEDS)
define CHAOS_RUN
@from=$$(date +%s); rc=0; UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  $(CHAOS_LIMIT) $< $(1) --seeds $(WINDOW) --keep-going $(CHAOS_FLAGS) || rc=$$?; \
  s=$$(($$(date +%s) - from)); echo "chaos: $(@:chaos-run-%=%) took $$((s / 60)) min $$((s % 60)) s, exit $$rc"; exit $$rc
endef
chaos-run-touch: $(BUILD)/$(if $(CHAOS_ASAN),snap-asan,snap)
	$(call CHAOS_RUN,--touch-sweep)
chaos-run-%: $(BUILD)/$(if $(CHAOS_ASAN),asan/,)%
	$(call CHAOS_RUN)

# libFuzzer on every parser (host/fuzz.h, host/fuzz_main.cpp): clang only, under ASan + UBSan, coverage-guided from the
# committed corpus (host/fuzz/<target>/), FUZZ_SECONDS a target. What it learns stays in build/fuzz/corpus/; a crash
# is written to build/fuzz/crashes/<target>-crash-* and the run fails. Replay one with any compiler:
#   build/host/asan/test_fuzz --target rally build/fuzz/crashes/rally-crash-...   (the plain build may miss a sanitizer's find)
# then commit it as host/fuzz/<target>/crash-<name>, so every `make test` holds the fix. CI: the Chaos workflow (chaos.yml).
FUZZ_CXX ?= clang++
FUZZ_SAN := $(ASAN) -fno-sanitize-recover=undefined
FUZZ_SECONDS ?= 60
FUZZ_TARGETS ?= $(notdir $(wildcard host/fuzz/*))
$(FUZZ)/obj/%.o: %.cpp Makefile
	mkdir -p $(@D) && $(FUZZ_CXX) $(CXXFLAGS) $(FUZZ_SAN) -fsanitize=fuzzer-no-link -MMD -MP -c $< -o $@
$(FUZZ)/porthole-fuzz: $(call objs,$(FUZZ)/obj,$(SRC) host/fuzz_main.cpp)
	$(FUZZ_CXX) $(FUZZ_SAN) -fsanitize=fuzzer $^ -o $@ $(HOST_LIBS)
# One target a job: `make -k -O -j4 fuzz` runs four at once and every one to its end.
fuzz: $(FUZZ_TARGETS:%=fuzz-%)
# libFuzzer's own status counts too: a target it cannot start writes no crash file. Earlier runs' crashes go first.
fuzz-%: $(FUZZ)/porthole-fuzz
	@mkdir -p $(FUZZ)/corpus/$* $(FUZZ)/crashes; rm -f $(FUZZ)/crashes/$*-*; echo "fuzz: $* for $(FUZZ_SECONDS) s"
	@FUZZ_TARGET=$* $< -max_total_time=$(FUZZ_SECONDS) -timeout=10 -max_len=16384 -print_final_stats=1 \
	  -artifact_prefix=$(FUZZ)/crashes/$*- $(FUZZ)/corpus/$* host/fuzz/$* > $(FUZZ)/$*.log 2>&1; status=$$?; \
	  grep -v '^#[0-9]' $(FUZZ)/$*.log; \
	  for f in $(FUZZ)/crashes/$*-*; do [ -e "$$f" ] || continue; echo "fuzz: FAILED $*: $$f"; \
	    echo "  replay: make build/host/asan/test_fuzz && UBSAN_OPTIONS=halt_on_error=1 build/host/asan/test_fuzz --target $* $$f"; status=1; done; \
	  [ $$status = 0 ] || echo "fuzz: FAILED $* (libFuzzer exit $$status)"; exit $$status

# App-specific static checks. ruff/shellcheck run from the repo-root pre-commit, not here.
# snap is here so check compiles every source (with -Werror) in seconds.
lint: snap $(BUILD)/island_bench $(GAME_LIBS)
	@bad=$$(grep -L '"host/check\.h"' host/test_*.cpp); [ -z "$$bad" ] || { echo "include \"host/check.h\", not <assert.h> (it refuses a build that turns the asserts off): $$bad"; exit 1; }
	echo '#include "api/services.h"' | $(CC) -x c -std=c11 -Wall -Wextra -Wpedantic -Werror -Ios -fsyntax-only -   # the services table stays plain C
	$(PY) tools/test_flash_report.py
	$(PY) tools/test_fontpack.py
	$(PY) tools/test_isr_ram.py
	$(PY) tools/compression_oracle.py
	$(PY) games/toy-town-life/tools/toytown_art.py --check
	$(PY) tools/test_playtest_runner.py
	$(PY) tools/same.py --selftest
	$(PY) tools/boundary.py --selftest
	$(PY) tools/boundary.py --strict
	$(PY) tools/names.py --selftest
	$(PY) tools/names.py
	$(PY) tools/tangle_trace.py selftest
	$(PY) games/living-kingdom/tools/content.py --check
	$(PY) games/living-kingdom/tools/test_content.py
	$(PY) games/living-kingdom/tools/kingdom_art.py --check
	$(PY) games/living-kingdom/tools/font.py --check
	$(PY) tools/check_rgb_driver.py
	$(PY) tools/timezones.py --check
	$(PY) tools/news.py --check
	$(PY) games/starfighter/tools/art.py --check
	$(PY) games/racing/tools/art.py --check
	$(PY) games/racing/tools/pictures.py --check
	$(PY) games/racing/tools/font.py --check
	$(PY) games/lemon-lane/tools/lemon_art.py --check
	$(PY) games/goldwake/tools/goldwake_art.py --check
	$(PY) tools/launcher_icons.py --check
	$(PY) tools/pumpkin_goldens.py
	$(PY) games/pumpkin-hide-seek/tools/gpt_art.py --check
	$(PY) games/whereabouts/tools/content.py --check
	$(PY) games/whereabouts/tools/flags.py --check
	$(PY) games/fifty/tools/test_states.py
	$(PY) games/fifty/tools/states.py --check
	$(PY) games/pets-club/tools/check_content.py
	$(PY) games/pets-club/tools/check_books_uk.py
	$(PY) games/pets-club/tools/check_learn.py
	$(PY) games/pets-club/tools/uk_words.py --check
	$(PY) games/pets-club/tools/art.py --check
	$(PY) games/pets-club/tools/covers.py --check
	$(PY) games/pets-club/tools/pictures.py --check
	$(PY) tools/shell_art.py --check
	$(PY) tools/harbor_art.py --check
	$(PY) tools/showcase_art.py --check
	$(PY) games/biscuit/tools/check_content.py
	@command -v node >/dev/null || { [ -z "$(REQUIRE_NODE)" ] || { echo "node not found and REQUIRE_NODE is set"; exit 1; }; \
	  echo "node not found: skipping Biscuit art and One More Night tests (install Node 22, see /.tool-versions)"; exit 0; }; \
	  ../../tools/fail-on-warning.sh 'Warning: ' node $(NODE_ART) --check && \
	  ../../tools/fail-on-warning.sh 'Warning: ' node games/one-more-night/tools/globe.mjs --check && \
	  ../../tools/fail-on-warning.sh 'Warning: ' node games/one-more-night/tools/pack-card.mjs --check && \
	  ../../tools/fail-on-warning.sh 'Warning: ' node --test games/one-more-night/test.mjs games/one-more-night/tools/test-review.mjs ../../platform/test-asset-packs.mjs

# What pre-commit runs: seconds, not minutes.
check: lint test

# Everything CI runs for this app except the firmware build. The scripted playtests run once, in coverage; the tests
# run at -O1 too (seconds), since optimization is where miscompiles and UB show (issue #22), and under the sanitizers.
# The windowed sim is built wherever SDL is installed (only host/sim.cpp's HAVE_SDL half is new work), so a change that
# breaks it fails here and not on the next person's `make sim`. REQUIRE_SDL=1 (CI): a missing SDL fails, not skips.
ci: lint test test-asan coverage playtest-monkey $(if $(SDL_CFLAGS)$(REQUIRE_SDL),sim)

# Line coverage of os/, shell/, games/*/ and addons/*/ (sources and headers) and of the firmware headers the host can build, from
# the host tests plus the non-monkey playtests, as Cobertura XML. firmware/*.cpp builds only for the board, so the
# number says nothing about it: the recipe prints how many lines that is.
# Separate objects keep the .gcno/.gcda names predictable for both gcc and clang. COV_MIN: 98.52% measured
# (gcc) on 2026-11-09 after the Pets Club farm and shelter landed; raise it as coverage grows, never lower it.
COV_MIN := 98.45
# -O1 as the plain build: the playtests take half the time of -O0, for the same line number (98.9 %, 2026-12-17).
COV_CXXFLAGS = -std=c++2b -O1 -g --coverage $(HOST_FLAGS)
COV_SCENARIOS := $(foreach f,$(wildcard tests/playtests/*.txt),$(if $(findstring monkey,$(f)),,$(basename $(notdir $(f)))))
# gcovr has no switch to fail on its own (WARNING) lines, so tools/fail-on-warning.sh does it.
# GCOVR_HITS below needs gcovr 8.3: an older gcovr on PATH is passed over for uvx.
GCOVR ?= $(shell gcovr --version 2>/dev/null | awk 'NR==1 { split($$2, v, "."); if (v[1] > 8 || (v[1] == 8 && v[2] >= 3)) print "gcovr" }' | grep . || echo "uvx --from 'gcovr>=8.3' gcovr")
# gcovr rejects a line hit more than 2^32 times as gcc bug 68080 (whose counts are garbage near 2^64). The RGB565 fill
# loop in os/api/gfx565.cpp really runs that often: the render checks paint billions of pixels. 2^40 still catches the bug.
GCOVR_HITS := --gcov-suspicious-hits-threshold 1099511627776
# A header's template or inline function is compiled once for each user. A line counts as run when any copy ran it:
# gcovr 8.3 always counted that way, later ones count every copy apart unless told to merge.
GCOVR_MERGE = $(shell $(GCOVR) --help | grep -q -- --merge-lines && echo --merge-lines)
# ponytail: keyed on the OS, so it assumes Apple clang on macOS and gcc elsewhere; pass GCOV=... for other mixes.
ifeq ($(shell uname -s),Darwin)
GCOV ?= xcrun llvm-cov gcov
else
GCOV ?= gcov
endif

$(COV)/obj/%.o: %.cpp Makefile
	$(call compile,$(COV_CXXFLAGS))
$(foreach t,$(TESTS),$(eval $(COV)/$(t): $(call objs,$(COV)/obj,$($(t)_SRC) host/$(t).cpp)))
$(COV)/test_%:
	$(CXX) --coverage $^ -o $@ $(HOST_LIBS)
$(COV)/snap: $(call objs,$(COV)/obj,$(SRC) host/sim.cpp)
	$(CXX) --coverage $^ -o $@ $(HOST_LIBS)

# Objects stay between runs; the counts (.gcda) start from zero each time. The tests and the playtests all run at
# once: the coverage runtime locks each .gcda while it merges into it. Coverage counters slow them, hence the time scale.
cov-reset:
	mkdir -p $(COV) && find $(COV) -name '*.gcda' -delete
cov-run-%: $(COV)/% cov-reset
	$<
cov-playtest: $(COV)/snap cov-reset
	PLAYTEST_SNAP=$(COV)/snap PLAYTEST_OUT=$(COV)/playtest PLAYTEST_TIMEOUT_SCALE=3 $(PY) tools/playtest.py $(COV_SCENARIOS)
coverage: $(TESTS:%=cov-run-%) cov-playtest
	../../tools/fail-on-warning.sh '\((WARNING|ERROR)\)' $(GCOVR) $(GCOVR_HITS) $(GCOVR_MERGE) -j $(NPROC) --root . --filter '(os|shell|games|addons|firmware)/.*\.(cpp|h)$$' --gcov-executable "$(GCOV)" --cobertura $(COV)/coverage.xml \
	  --txt --print-summary --fail-under-line $(COV_MIN) $(COV)/obj
	@echo "not measured (builds only for the board): firmware/*.cpp, $$(cat firmware/*.cpp | wc -l | tr -d ' ') lines"

art:
	python3 games/toy-town-life/tools/toytown_art.py
	python3 games/living-kingdom/tools/kingdom_art.py
	python3 games/living-kingdom/tools/font.py
	python3 games/starfighter/tools/art.py
	python3 games/racing/tools/art.py
	python3 games/racing/tools/pictures.py
	python3 games/lemon-lane/tools/lemon_art.py
	python3 games/goldwake/tools/goldwake_art.py
	python3 tools/launcher_icons.py
	python3 games/pets-club/tools/art.py
	python3 tools/shell_art.py
	python3 tools/harbor_art.py
	python3 games/pumpkin-hide-seek/tools/gpt_art.py
	node $(NODE_ART)

# The Wrong Island: build/host/island.bin for the simulator and SD card. Requires Playwright with Chromium.
island-card: snap $(BUILD)/island_bench
	../../tools/fail-on-warning.sh 'Warning: ' node games/one-more-night/tools/pack-card.mjs
	ISLAND_VERIFY="$(CURDIR)/$(BUILD)/island.bin" ../../tools/fail-on-warning.sh 'Warning: ' node --test games/one-more-night/tools/test-review.mjs

webemu: snap
	python3 tools/webemu.py

# The sim for a browser (shipped with each versioned firmware release): every source through Emscripten into
# build/web/porthole.js + .wasm. Needs em++ on PATH (emsdk). Rebuilds whole every time; it is only CI's and a test's.
EMXX ?= em++
WEB_ZLIB ?= -sUSE_ZLIB=1
web: $(KIWI_H)
	mkdir -p build/web
	$(EMXX) -std=c++2b -O2 $(HOST_FLAGS) $(SRC) host/sim.cpp $(WEB_ZLIB) -o build/web/porthole.js \
	  -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web -sEXPORTED_FUNCTIONS=_main,_web_cmd,_web_frame \
	  -sEXPORTED_RUNTIME_METHODS=ccall,HEAPU8,FS,ENV

# PlatformIO exits 0 on its own "Warning!" lines (an unknown platformio.ini option, say); the wrapper fails on them.
firmware:
	../../tools/fail-on-warning.sh '^Warning!' pio run -e firmware
	$(PY) ../../tools/ota_size.py .pio/build/firmware/firmware.bin

flash-report: firmware
	$(PY) tools/flash_report.py

factory:
	../../tools/fail-on-warning.sh '^Warning!' pio run -e firmware -t factory
	$(PY) ../../tools/ota_size.py .pio/build/firmware/firmware.bin

# safe_flash backs up the saves and refuses a build older than the board, then runs the upload (tools/safe_flash.py).
flash: firmware  # build first: after the backup the board waits in its bootloader for the upload
	$(PY) ../../tools/safe_flash.py --port "$(PORT)" -- pio run -e firmware -t upload

# A published release (VER=beta, the default; stable; or x.y.z) over USB, saves kept (tools/flash_release.py).
flash-release:
	$(PY) ../../tools/flash_release.py "$(VER)" "$(PORT)"

monitor:
	pio device monitor -b 115200 $(if $(PORT),-p $(PORT))

clean:
	rm -rf build

# Kiwi's model as C arrays for os/lines_writer.cpp (llm/embed.py; 276 KB, so written at build time, not committed). Every
# flavor's lines_writer.o waits for it; its -MMD dependency file takes over after the first build.
$(KIWI_H): llm/embed.py llm/models/kiwi.pq8 llm/models/tok512.bin
	$(PY) llm/embed.py
	touch $@
$(foreach d,$(OBJ_DIRS),$(d)/os/lines_writer.o): $(KIWI_H)

.PHONY: all sim snap snap-asan same playtest playtest-monkey playtest-touch test run-touch-sweep test-asan chaos fuzz lint check ci coverage cov-reset cov-playtest art island-card webemu web firmware factory flash flash-release monitor clean flash-report
-include $(shell find build -name '*.d' 2>/dev/null)
