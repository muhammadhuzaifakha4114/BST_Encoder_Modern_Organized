# BST Encoder & Smart Dictionary — organized build configuration
CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2
CPPFLAGS += -Iinclude

CLI_TARGET = bst_encoder
WEB_TARGET = bst_web
TEST_TARGET = bst_tests

CORE_SRCS = src/BST.cpp src/EncoderDecoder.cpp src/Performance.cpp \
            src/UndoRedo.cpp src/MessageHistory.cpp src/CircularQueue.cpp \
            src/Frequency.cpp src/AVLTree.cpp src/DictBST.cpp \
            src/DictAVL.cpp src/DictManager.cpp
CLI_SRCS = src/main.cpp src/ExtraMenu.cpp src/InputUtils.cpp $(CORE_SRCS)
WEB_SRCS = src/web_main.cpp src/DictApi.cpp $(CORE_SRCS)
TEST_SRCS = tests/tests.cpp $(CORE_SRCS) src/ExtraMenu.cpp src/InputUtils.cpp

ifeq ($(OS),Windows_NT)
  WEB_LIBS = -lws2_32
  LDFLAGS += -Wl,--stack,67108864
endif

.PHONY: all clean test
all: $(CLI_TARGET) $(WEB_TARGET)

$(CLI_TARGET): $(CLI_SRCS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o $@ $(CLI_SRCS) $(LDFLAGS)

$(WEB_TARGET): $(WEB_SRCS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o $@ $(WEB_SRCS) $(WEB_LIBS) $(LDFLAGS)

$(TEST_TARGET): $(TEST_SRCS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o $@ $(TEST_SRCS) $(LDFLAGS)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(CLI_TARGET) $(WEB_TARGET) $(TEST_TARGET) *.o src/*.o tests/*.o
