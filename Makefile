CXX = clang++
CXXFLAGS = -std=c++17 -Wall -Wextra
LDFLAGS = -framework Hypervisor

TARGET = hypervisor
SRC = src/main.cpp

GUEST_SRC = guest/kernel.S
GUEST_OBJ = guest/kernel.o
GUEST_MACHO = guest/kernel.macho
GUEST_BIN = guest.bin

TOOLS_DIR = tools

.PHONY: all clean

all: $(TARGET) $(GUEST_BIN)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^
	codesign --entitlements entitlements.plist --force -s - $@

$(GUEST_BIN): $(GUEST_SRC)
	clang -target arm64-apple-darwin -c $(GUEST_SRC) -o $(GUEST_OBJ)
	ld -e _start -preload -o $(GUEST_MACHO) $(GUEST_OBJ)
	python3 $(TOOLS_DIR)/extract_bin.py $(GUEST_MACHO) $@

clean:
	rm -f $(TARGET) $(GUEST_OBJ) $(GUEST_MACHO) $(GUEST_BIN)
