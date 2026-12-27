CXX = g++
WINDRES = windres
TARGET = display-toolkit.exe
CXXFLAGS = -O2 -std=c++17 -Wall -Wextra -DWIN32_LEAN_AND_MEAN
LDFLAGS = -municode -mwindows -static-libgcc -static-libstdc++
LIBS = -lgdiplus -lcomctl32 -lcomdlg32 -lshell32 -lole32 -luxtheme
.PHONY: all clean rebuild
all: $(TARGET)
$(TARGET): main.o display-toolkit.o
	$(CXX) $^ -o $@ $(LDFLAGS) $(LIBS)
main.o: main.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@
display-toolkit.o: display-toolkit.rc
	$(WINDRES) -i display-toolkit.rc -o $@ -O coff
clean:
	rm -f main.o display-toolkit.o $(TARGET)
rebuild: clean all
