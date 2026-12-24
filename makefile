CXX = g++

SRC = src/*.cpp
OUT = build/app.exe

CXXFLAGS =  -Ivendor/GLFW/include -IVendor\vulkan\Include -IInclude
LDFLAGS = -Lvendor/GLFW/lib-mingw-w64 -LVendor\vulkan\Lib
LIBSLINK = -lglfw3  -lopengl32 -luser32 -lgdi32 -lcomdlg32 -lvulkan-1
all:
	$(CXX) $(SRC) -o $(OUT) $(CXXFLAGS) $(LDFLAGS) $(LIBSLINK)
run:
	./build/app.exe
