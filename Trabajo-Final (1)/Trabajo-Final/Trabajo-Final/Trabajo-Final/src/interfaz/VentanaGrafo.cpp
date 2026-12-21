#include "VentanaGrafo.h"
#include "Dibujo.h"
#include "ProcesoVentana.h"
#include <algorithm>
#include <cmath>

using namespace Dibujo;

namespace {

const Color CESPED{0.90, 0.93, 0.86};
const Color BORDE_CAMPUS{0.76, 0.81, 0.70};
const double ALTO_TITULO = 80, ALTO_RESUMEN = 100;

std::string metros(long long m) { return std::to_string(m) + " m"; }

class PlanoCampus : public ContenidoVentana {
private:
    EscenaGrafo escena;
    double ix = 0, iy = 0, iw = 1, ih = 1;     // zona donde van los edificios

    double px(int v) const { return ix + escena.nodos[v].x * iw; }
    double py(int v) const { return iy + escena.nodos[v].y * ih; }

    bool enRuta(int a, int b) const {
        const std::vector<int>& r = escena.ruta;
        for (size_t i = 1; i < r.size(); i++) {
            if ((r[i - 1] == a && r[i] == b) || (r[i - 1] == b && r[i] == a)) return true;
        }
        return false;
    }

    void dibujarTerreno(cairo_t* c, double x, double y, double w, double h) {
        rectangulo(c, x, y, w, h, 6);
        usar(c, CESPED);
        cairo_fill_preserve(c);
        usar(c, BORDE_CAMPUS);
        cairo_set_line_width(c, 1.5);
        cairo_stroke(c);
        texto(c, x + w - 12, y + h - 14, "ESPE · Campus Sangolquí", 11, false, GRIS, Lado::DERECHA);

        // Zona de los edificios, con margen para los nombres
        ix = x + 60;
        iy = y + 40;
        iw = w - 130;
        ih = h - 86;
    }

    void dibujarCaminos(cairo_t* c) const {
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        for (const AristaEscena& a : escena.aristas) {
            const double guion[] = {7, 6};
            if (a.estado == EstadoArista::CERRADA) {
                cairo_set_dash(c, guion, 2, 0);
                usar(c, ACENTO, 0.55);
                cairo_set_line_width(c, 2);
            } else if (a.estado == EstadoArista::NUEVA) {
                usar(c, VERDE);
                cairo_set_line_width(c, 4);
            } else {
                usar(c, LINEA);
                cairo_set_line_width(c, 3);
            }
            cairo_move_to(c, px(a.a), py(a.a));
            cairo_line_to(c, px(a.b), py(a.b));
            cairo_stroke(c);
            cairo_set_dash(c, nullptr, 0, 0);
        }

        // La ruta mas corta encima de todo
        if (escena.ruta.size() > 1) {
            usar(c, ACENTO);
            cairo_set_line_width(c, 6);
            cairo_move_to(c, px(escena.ruta[0]), py(escena.ruta[0]));
            for (size_t i = 1; i < escena.ruta.size(); i++) cairo_line_to(c, px(escena.ruta[i]), py(escena.ruta[i]));
            cairo_stroke(c);
        }

        // Cada peso se escribe en el primer punto libre del camino (cerca del centro), para que
        // dos caminos que se cruzan no encimen sus metros. Se guarda el centro y medio ancho.
        struct Ocupado { double x, y, medioAncho; };
        std::vector<Ocupado> ocupados;
        for (size_t i = 0; i < escena.nodos.size(); i++) ocupados.push_back({px(static_cast<int>(i)), py(static_cast<int>(i)), 32});
        for (const AristaEscena& a : escena.aristas) {
            const bool ruta = enRuta(a.a, a.b) && a.estado != EstadoArista::CERRADA;
            std::string etiqueta = metros(a.peso);
            Color k = GRIS;
            if (a.estado == EstadoArista::CERRADA) { etiqueta = "cerrado · " + etiqueta; k = ACENTO; }
            if (a.estado == EstadoArista::NUEVA) { etiqueta = "nuevo · " + etiqueta; k = VERDE; }
            if (ruta) k = ACENTO;

            const double medio = medir(c, etiqueta, 12, ruta) / 2 + 4;
            const double PUNTOS[] = {0.5, 0.38, 0.62, 0.28, 0.72};
            double x = 0, y = 0;
            for (double t : PUNTOS) {
                x = px(a.a) + (px(a.b) - px(a.a)) * t;
                y = py(a.a) + (py(a.b) - py(a.a)) * t;
                bool libre = true;
                for (const Ocupado& o : ocupados) {
                    libre = libre && (std::fabs(o.x - x) > o.medioAncho + medio || std::fabs(o.y - y) > 22);
                }
                if (libre) break;
            }
            ocupados.push_back({x, y, medio});
            textoConContorno(c, x, y, etiqueta, 12, ruta, k, CESPED);
        }
    }

    void dibujarEdificios(cairo_t* c) const {
        const double W = 56, H = 30;
        for (size_t i = 0; i < escena.nodos.size(); i++) {
            const int v = static_cast<int>(i);
            const double x = px(v), y = py(v);
            const bool extremo = (v == escena.origen || v == escena.destino) && !escena.ruta.empty();
            const bool ruta = std::find(escena.ruta.begin(), escena.ruta.end(), v) != escena.ruta.end();

            rectangulo(c, x - W / 2, y - H / 2, W, H, 4);
            usar(c, extremo ? ACENTO : BLANCO);
            cairo_fill_preserve(c);
            usar(c, ruta ? ACENTO : TINTA, ruta ? 1 : 0.55);
            cairo_set_line_width(c, ruta ? 2.4 : 1.2);
            cairo_stroke(c);
            texto(c, x, y, escena.nodos[i].codigo, 13, true, extremo ? BLANCO : (ruta ? ACENTO : TINTA), Lado::CENTRO);
            textoConContorno(c, x, y + H / 2 + 11, escena.nodos[i].nombre, 11.5, false, TINTA, CESPED);
            if (v == escena.origen || v == escena.destino) {
                textoConContorno(c, x, y - H / 2 - 10, v == escena.origen ? "ORIGEN" : "DESTINO", 10.5, true,
                                 ACENTO, CESPED);
            }
        }
    }

    // Resumen debajo del plano, solo texto: la ruta, los tramos y el total
    void dibujarResumen(cairo_t* c, double x, double y, double w) const {
        usar(c, FILETE);
        cairo_set_line_width(c, 1);
        cairo_move_to(c, x, y + 0.5);
        cairo_line_to(c, x + w, y + 0.5);
        cairo_stroke(c);
        if (escena.origen < 0 || escena.destino < 0) return;

        texto(c, x, y + 24, "Ruta más corta (Dijkstra)", 15, true, TINTA);
        if (escena.ruta.empty()) {
            texto(c, x, y + 52, "No existe un camino entre " + escena.nodos[escena.origen].nombre + " y " +
                  escena.nodos[escena.destino].nombre + ".", 13, false, ACENTO, Lado::IZQUIERDA, w);
            return;
        }
        texto(c, x + w, y + 24, "Distancia total: " + metros(escena.distancia[escena.destino]) + "  ·  aprox. " +
              std::to_string(escena.minutos) + " min a pie", 15, true, TINTA, Lado::DERECHA);

        std::string lugares, tramos;
        for (size_t i = 0; i < escena.ruta.size(); i++) {
            lugares += (i ? "  →  " : "") + escena.nodos[escena.ruta[i]].nombre;
            if (i > 0) tramos += (i > 1 ? " + " : "") + metros(escena.pesoEntre(escena.ruta[i - 1], escena.ruta[i]));
        }
        texto(c, x, y + 52, lugares, 13, false, TINTA, Lado::IZQUIERDA, w);
        texto(c, x, y + 76, "Tramos: " + tramos + " = " + metros(escena.distancia[escena.destino]), 13, false, GRIS,
              Lado::IZQUIERDA, w);
    }

public:
    explicit PlanoCampus(const EscenaGrafo& e) : escena(e) {}

    void dibujar(cairo_t* c, double w, double h) override {
        usar(c, PAPEL);
        cairo_paint(c);
        texto(c, 28, 32, escena.titulo, 19, true, TINTA, Lado::IZQUIERDA, w - 56);
        texto(c, 28, 56, "Plano de referencia: los caminos muestran su distancia en metros.  Esc cierra la ventana.",
              12, false, GRIS);
        dibujarTerreno(c, 24, ALTO_TITULO, w - 48, h - ALTO_TITULO - ALTO_RESUMEN - 24);
        dibujarCaminos(c);
        dibujarEdificios(c);
        dibujarResumen(c, 28, h - ALTO_RESUMEN - 6, w - 56);
    }
};

}

bool VentanaGrafo::abrir(const EscenaGrafo& escena) {
    if (escena.nodos.empty()) return false;
    return ProcesoVentana::abrir("ESPE · Plano del campus", [&escena] {
        return std::unique_ptr<ContenidoVentana>(new PlanoCampus(escena));
    });
}

bool VentanaGrafo::guardarImagen(const EscenaGrafo& escena, const std::string& archivo, int ancho, int alto) {
    PlanoCampus plano(escena);
    return ProcesoVentana::guardarImagen(plano, archivo, ancho, alto);
}
