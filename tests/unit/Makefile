# Host (PC) unit tests for Final_Climbing_Code.
#
#   make          build and run every test
#   make clean    delete build output
#
# From Windows (repo root):  wsl make -C tests/unit

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -g
SKETCH    = ../../Final_Climbing_Code
INCLUDES  = -Imocks -Ifakes -I. -I$(SKETCH)
BUILD     = build

ARDUINO = mocks/arduino_mock.cpp
DEPS    = $(wildcard $(SKETCH)/*.h $(SKETCH)/*.cpp $(SKETCH)/*.ino mocks/*.h mocks/*.cpp fakes/*.h fakes/*.cpp *.h)

TESTS = test_config test_button test_claw test_rod test_distance_sensors \
        test_camera_logger test_climb_state_machine test_climb_no_button test_main

# Extra sources each test links against
SRCS_test_config               = $(ARDUINO)
SRCS_test_button               = $(SKETCH)/button.cpp $(ARDUINO)
SRCS_test_claw                 = $(SKETCH)/claw.cpp $(ARDUINO)
SRCS_test_rod                  = $(SKETCH)/rod.cpp $(ARDUINO)
SRCS_test_distance_sensors     = $(SKETCH)/distance_sensors.cpp mocks/tof_mock.cpp $(ARDUINO)
SRCS_test_camera_logger        = mocks/sd_mock.cpp mocks/arducam_mock.cpp $(ARDUINO)
SRCS_test_climb_state_machine  = fakes/fake_modules.cpp $(ARDUINO)
SRCS_test_climb_no_button      = fakes/fake_modules.cpp $(ARDUINO)

# The button tests need the button turned on, whatever config.h says
FLAGS_test_button              = -DUSE_START_BUTTON=1
SRCS_test_main                 = fakes/fake_modules.cpp $(ARDUINO)

BINS = $(addprefix $(BUILD)/,$(TESTS))

all: test

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%: %.cpp $(DEPS) | $(BUILD)
	$(CXX) $(CXXFLAGS) $(FLAGS_$*) $(INCLUDES) -o $@ $< $(SRCS_$*)

test: $(BINS)
	@failed=0; \
	for t in $(BINS); do ./$$t || failed=1; done; \
	if [ $$failed -eq 0 ]; then echo "ALL TESTS PASSED"; else echo "SOME TESTS FAILED"; fi; \
	exit $$failed

clean:
	rm -rf $(BUILD)

.PHONY: all test clean
