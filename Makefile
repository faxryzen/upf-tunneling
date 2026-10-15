CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -O3 -MMD -MP
INCLUD = -I./libs -I./src

TARGET = tun
SRCS = $(wildcard src/*.cpp)
OBJS = $(patsubst %.cpp, out/%.o, $(SRCS))
UT_OBJS  = $(patsubst %.cpp, out/%.o, $(wildcard src/ut/*.cpp))
CORE_OBJS = $(filter-out out/src/tun.o, $(OBJS))

all: out/$(TARGET)

out/$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(INCLUD) -o $@ $(OBJS)

out/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUD) -c $< -o $@

# for unit tests:
ut-types: out/src/ut/types.o $(CORE_OBJS)
	@mkdir -p out
	$(CXX) $(CXXFLAGS) $(INCLUD) -o out/ut-types $^ $(LIBS)
	@echo "================ RUNNING TEST: types ================"
	@./out/ut-types

clean:
	rm -rf out

-include $(OBJS:.o=.d) $(UT_OBJS:.o=.d)
