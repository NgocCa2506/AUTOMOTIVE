# [TEST ONLY] Unit test of APP_QT/src/core (plain C++, no Qt):  make -C tests/core
CXX ?= g++
all:
	@mkdir -p out
	$(CXX) -std=c++11 -Wall -Wextra -I../../src/core test_core.cpp ../../src/core/VehicleLogic.cpp ../../src/core/LinkProtocol.cpp ../../src/core/UpdateText.cpp ../../src/core/NotificationText.cpp -o out/test_core
	./out/test_core
clean:
	rm -rf out
