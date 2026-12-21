# Sistema de Control Docente · ESPE
#
#   make          compila el programa  -> bin/control-docente
#   make run      compila y ejecuta el programa
#   make test     compila y ejecuta las pruebas unitarias
#   make clean    borra todo lo compilado
#
# El programa se ejecuta SIEMPRE desde esta carpeta (la raiz del proyecto),
# porque lee y guarda sus datos en la carpeta datos/.

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2
SRC_DIRS := src src/estructuras src/modelo src/servicios src/interfaz src/controladores
INCLUDES := $(addprefix -I,$(SRC_DIRS))

# Librerias de la ventana del grafo (en Arch/CachyOS: sudo pacman -S sdl2-compat pango)
LIBRERIAS := sdl2 pangocairo
ifneq ($(MAKECMDGOALS),clean)
ifneq ($(shell pkg-config --exists $(LIBRERIAS) && echo si),si)
$(error Faltan librerias graficas. Instale: sudo pacman -S sdl2-compat pango pkgconf)
endif
endif
INC_LIBS := $(shell pkg-config --cflags $(LIBRERIAS))
LDLIBS   := $(shell pkg-config --libs $(LIBRERIAS))

SRC      := $(foreach d,$(SRC_DIRS),$(wildcard $(d)/*.cpp))
SRC_LIB  := $(filter-out src/main.cpp,$(SRC))
TESTS    := $(wildcard pruebas/*.cpp)

OBJ_DIR  := build
OBJ_LIB  := $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(SRC_LIB))
OBJ_MAIN := $(OBJ_DIR)/src/main.o
OBJ_TEST := $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(TESTS))

PROGRAMA := bin/control-docente
PRUEBAS  := bin/pruebas

.PHONY: all run test clean

all: $(PROGRAMA)

$(PROGRAMA): $(OBJ_LIB) $(OBJ_MAIN)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

$(PRUEBAS): $(OBJ_LIB) $(OBJ_TEST)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

# -MMD -MP genera las dependencias de cada .h para recompilar solo lo necesario
$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(INC_LIBS) -MMD -MP -c $< -o $@

run: $(PROGRAMA)
	./$(PROGRAMA)

test: $(PRUEBAS)
	./$(PRUEBAS)

clean:
	rm -rf $(OBJ_DIR) bin

-include $(OBJ_LIB:.o=.d) $(OBJ_MAIN:.o=.d) $(OBJ_TEST:.o=.d)
