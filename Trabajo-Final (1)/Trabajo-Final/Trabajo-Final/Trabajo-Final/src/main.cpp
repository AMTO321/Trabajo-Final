// Sistema de Control Docente · ESPE
// Proyecto de Estructura de Datos (ESPE).
//
// Se ejecuta desde la raiz del proyecto (la carpeta que contiene datos/):
//   make run      o bien      ./bin/control-docente
#include <iostream>
#include <stdexcept>
#include <unistd.h>
#include "controlador.h"
#include "Pantalla.h"
#include "Estilo.h"

namespace {
const char* CARPETA_DATOS = "datos/";

// Interactivo solo si se usa desde una terminal real (no con la entrada redirigida)
bool esTerminal() { return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO); }
}

int main() {
    Pantalla::configurar(esTerminal());
    Estilo::activarColores(false);   // consola en texto plano, sin colores
    try {
        Controlador sistema(CARPETA_DATOS);
        sistema.iniciar();
    } catch (const std::runtime_error&) {
        std::cout << "\n";
        Pantalla::info("Entrada finalizada. Cerrando el sistema.");
    }
    return 0;
}
