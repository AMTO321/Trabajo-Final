#ifndef VENTANAARBOL_H
#define VENTANAARBOL_H

#include <string>

class ArbolNario;

// Ventana con el arbol n-ario dibujado de izquierda a derecha (raiz a la izquierda, hojas a
// la derecha). Un clic en un nodo abre o cierra sus ramas; la rueda o arrastrar mueve la vista.
// Se abre en un proceso hijo (ver ProcesoVentana), igual que el plano del campus.
class VentanaArbol {
public:
    // 'resaltar': los nodos que contienen ese texto se marcan y sus ramas quedan abiertas.
    static bool abrir(const ArbolNario& arbol, const std::string& titulo, const std::string& resaltar = "");
    static bool guardarImagen(const ArbolNario& arbol, const std::string& titulo, const std::string& resaltar,
                              const std::string& archivo, bool todoAbierto = false);
};

#endif
