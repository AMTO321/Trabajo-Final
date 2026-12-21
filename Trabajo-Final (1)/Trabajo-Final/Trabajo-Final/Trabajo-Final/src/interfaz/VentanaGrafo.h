#ifndef VENTANAGRAFO_H
#define VENTANAGRAFO_H

#include <string>
#include "EscenaGrafo.h"

// Ventana con el plano del campus: caminos con sus metros y la ruta mas corta pintada.
// Se abre en un proceso hijo (ver ProcesoVentana), asi el menu sigue disponible.
class VentanaGrafo {
public:
    // false si no hay entorno grafico o la ventana no se pudo crear.
    static bool abrir(const EscenaGrafo& escena);
    // Dibuja el mismo plano en un PNG, sin abrir ninguna ventana.
    static bool guardarImagen(const EscenaGrafo& escena, const std::string& archivo, int ancho = 1200, int alto = 760);
};

#endif
