CXX:=g++
INSTALL_DIR:=/usr/local/bin
RESOURCE_DIR:=/usr/local/share

CFLAGS=-std=c++17 -fopenmp
INCLUDES=-I./include -I/usr/include -I/usr/include/opencv4 -I/include
LIBS=-L/usr/lib -L/lib -lopencv_core -lopencv_imgcodecs -lopencv_imgproc -lopencv_videoio
SRCS=src/main.cpp src/graphics.cpp src/graphics-render.cpp src/figure.cpp src/event.cpp src/astrObject.cpp src/math.cpp src/core.cpp

.PHONY: clean debug build install

build:
	mkdir -p build
	$(CXX) $(CFLAGS) -DRESOURCE_DIR="\"$(RESOURCE_DIR)/planetan\"" $(INCLUDES) -o build/ppe $(SRCS) $(LIBS)

debug:
	mkdir -p debug
	$(CXX) $(CFLAGS) -g -DDEBUG $(INCLUDES) -o debug/ppe-debug $(SRCS) $(LIBS)
	./debug/ppe-debug -v -f 15 -p 720 -b 3000000 -o ./debug/debug-result.webm example.ppc

install:
	mkdir -p $(RESOURCE_DIR)/planetan
	cp -u resources/* $(RESOURCE_DIR)/planetan/.
	cp -u build/ppe $(INSTALL_DIR)/.

clean:
	rm -rf debug/* build/*