CXX ?= g++
# Default compilation flags
CXXFLAGS = -O2 -std=c++17

# Allow overriding STROBE from command line (e.g., make STROBE=0). Defaults to 1 (ON).
STROBE ?= 1
CXXFLAGS += -DSTROBE=$(STROBE)

TARGET = camtrigger
SRC = camtrigger.cpp
RULE_FILE = 99-see3cam.rules

# Installation paths
BINDIR = /usr/local/bin
UDEVDIR = /etc/udev/rules.d

.PHONY: all clean install uninstall

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	@echo "Installing $(TARGET) to $(BINDIR)..."
	install -m 755 $(TARGET) $(BINDIR)/$(TARGET)
	@echo "Installing udev rules to $(UDEVDIR)..."
	install -m 644 $(RULE_FILE) $(UDEVDIR)/$(RULE_FILE)
	@echo "Reloading udev rules..."
	udevadm control --reload-rules
	udevadm trigger
	@echo "Installation complete!"

uninstall:
	@echo "Removing $(TARGET) from $(BINDIR)..."
	rm -f $(BINDIR)/$(TARGET)
	@echo "Removing udev rules from $(UDEVDIR)..."
	rm -f $(UDEVDIR)/$(RULE_FILE)
	@echo "Reloading udev rules..."
	udevadm control --reload-rules
	@echo "Uninstallation complete!"
