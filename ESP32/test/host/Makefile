# [TEST ONLY] ESP32 host tests (no board, no ESP32 SDK):
#   make -C test/host          syntax/type check of all sources + unit tests
# Co-simulation with the STM32 firmware: make -C ../STM32/Test_Host/cosim
CXX ?= g++
.PHONY: all check unit clean
all: check unit
check:
	./check.sh
unit:
	@mkdir -p out
	$(CXX) -std=c++11 -Wall -Wextra -I../../lib/Swc/src test_vehicle_logic.cpp ../../lib/Swc/src/VehicleData_Logic.cpp -o out/test_vehicle_logic
	./out/test_vehicle_logic
	$(CXX) -std=c++11 -Wall -Wextra -I../../lib/Swc/src -I../../lib/Cdd/src test_update_logic.cpp ../../lib/Swc/src/Update_Logic.cpp -o out/test_update_logic
	./out/test_update_logic
	$(CXX) -std=c++11 -Wall -Wextra -I../../lib/Swc/src test_notification_logic.cpp ../../lib/Swc/src/Notification_Logic.cpp -o out/test_notification_logic
	./out/test_notification_logic
clean:
	rm -rf out
