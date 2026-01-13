CXX := g++
CXXFLAGS := -Wall -Wextra -pedantic -std=c++17 -march=native

SRCDIR := src
OBJDIR := obj
BINDIR := bin

TARGET := $(BINDIR)/lab3

SOURCES := $(wildcard $(SRCDIR)/*.cpp)
OBJECTS := $(SOURCES:$(SRCDIR)/%.cpp=$(OBJDIR)/%.o)

all: $(TARGET)

$(TARGET): $(OBJECTS) | $(BINDIR)
	$(CXX) $(OBJECTS) -o $@

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BINDIR):
	mkdir -p $(BINDIR)

$(OBJDIR):
	mkdir -p $(OBJDIR)

format:
	find $(SRCDIR) -iname '*.hpp' -o -iname '*.cpp' | xargs clang-format -i

clean:
	rm -rf $(OBJDIR) $(BINDIR)

.PHONY: all clean format
