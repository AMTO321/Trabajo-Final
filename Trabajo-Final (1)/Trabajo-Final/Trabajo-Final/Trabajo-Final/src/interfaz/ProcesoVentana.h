#ifndef PROCESOVENTANA_H
#define PROCESOVENTANA_H

#include <functional>
#include <memory>
#include <string>
#include <SDL.h>
#include <cairo.h>

// Lo que se ve dentro de una ventana. Cada ventana (mapa, arbol) implementa estas dos funciones.
class ContenidoVentana {
public:
    virtual ~ContenidoVentana() {}
    // w y h son el tamanio logico; en ventanas pequenas todo se reduce en proporcion.
    virtual void dibujar(cairo_t* c, double w, double h) = 0;
    // (x, y) es la posicion del mouse en coordenadas logicas. true = hay que redibujar.
    virtual bool evento(const SDL_Event& e, double x, double y) { (void)e; (void)x; (void)y; return false; }
};

// Abre ventanas en un PROCESO HIJO creado con fork(): el sistema operativo le da su propia
// particion de memoria (una copia de los datos), asi el menu de la consola sigue funcionando
// mientras la ventana esta abierta y un fallo grafico no afecta a los datos del programa.
// Solo hay una ventana a la vez: al abrir otra se cierra la anterior.
namespace ProcesoVentana {

const double ANCHO_NORMAL = 1200;
const double ALTO_NORMAL = 760;

// 'crear' se ejecuta ya dentro del hijo. false si no hay escritorio o la ventana no se pudo abrir.
bool abrir(const std::string& titulo, std::function<std::unique_ptr<ContenidoVentana>()> crear);

// Dibuja el contenido en un PNG sin abrir ninguna ventana (util para pruebas e informes).
bool guardarImagen(ContenidoVentana& contenido, const std::string& archivo,
                   int ancho = static_cast<int>(ANCHO_NORMAL), int alto = static_cast<int>(ALTO_NORMAL));

}

#endif
