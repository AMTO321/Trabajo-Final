#ifndef DIBUJO_H
#define DIBUJO_H

#include <string>
#include <cairo.h>

// Herramientas de dibujo comunes a las ventanas graficas (mapa del campus y arbol n-ario).
// Estilo de plano impreso: fondo claro, tinta oscura y un solo color de acento.
struct Color {
    double r, g, b;
};

namespace Dibujo {

const Color PAPEL{0.965, 0.957, 0.937};      // fondo general
const Color BLANCO{1, 1, 1};
const Color TINTA{0.15, 0.16, 0.18};         // texto principal
const Color GRIS{0.42, 0.43, 0.45};          // texto secundario
const Color LINEA{0.60, 0.60, 0.58};         // caminos y conectores
const Color FILETE{0.80, 0.79, 0.76};        // bordes suaves
const Color ACENTO{0.75, 0.22, 0.17};        // ruta mas corta / lo importante
const Color AZUL{0.18, 0.36, 0.54};          // encabezados
const Color VERDE{0.18, 0.49, 0.20};         // caminos nuevos
const Color RESALTE{1.0, 0.95, 0.75};        // coincidencias de una busqueda

enum class Lado { IZQUIERDA, CENTRO, DERECHA };

void usar(cairo_t* c, const Color& k, double alfa = 1);
void rectangulo(cairo_t* c, double x, double y, double w, double h, double radio);

// Escribe una linea centrada verticalmente en y. Con 'ancho' > 0 recorta con "…".
// Devuelve el ancho ocupado en pixeles.
double texto(cairo_t* c, double x, double y, const std::string& s, double tamanio, bool negrita,
             const Color& k, Lado lado = Lado::IZQUIERDA, double ancho = 0);
double medir(cairo_t* c, const std::string& s, double tamanio, bool negrita);
// Texto con un contorno del color del fondo, para leerlo encima de una linea (como en los mapas)
void textoConContorno(cairo_t* c, double x, double y, const std::string& s, double tamanio, bool negrita,
                      const Color& k, const Color& contorno);

}

#endif
