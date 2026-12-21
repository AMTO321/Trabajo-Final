#include "VentanaArbol.h"
#include "ArbolNario.h"
#include "Dibujo.h"
#include "ProcesoVentana.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <vector>

using namespace Dibujo;

namespace {

const double ALTO_TITULO = 92, ALTO_NODO = 26, SEPARACION_FILAS = 34, SEPARACION_COLUMNAS = 46;

// Copia plana del arbol: cada nodo guarda los indices de sus hijos y si esta abierto
struct NodoVista {
    std::string texto;
    std::vector<int> hijos;
    int profundidad = 0;
    bool abierto = false;
    bool resaltado = false;
    double x = 0, y = 0, ancho = 0;    // calculados en cada dibujo
    bool visible = false;
};

bool contiene(const std::string& texto, const std::string& buscado) {
    if (buscado.empty() || buscado.size() > texto.size()) return false;
    for (size_t i = 0; i + buscado.size() <= texto.size(); i++) {
        size_t k = 0;
        while (k < buscado.size() && std::toupper(static_cast<unsigned char>(texto[i + k])) ==
                                         std::toupper(static_cast<unsigned char>(buscado[k]))) k++;
        if (k == buscado.size()) return true;
    }
    return false;
}

class VistaArbol : public ContenidoVentana {
private:
    std::string titulo;
    std::vector<NodoVista> nodos;     // nodos[0] es la raiz
    int totalNodos = 0, totalHojas = 0, altura = 0, coincidencias = 0;
    double desplazX = 0, desplazY = 0;
    bool arrastrando = false, seMovio = false;
    double ultimoX = 0, ultimoY = 0;

    // Recorrido en profundidad (preorden) que copia el arbol. Devuelve true si en esa rama hay
    // alguna coincidencia, para dejarla abierta.
    bool copiar(const NodoArbol* origen, int profundidad, const std::string& resaltar) {
        const int yo = static_cast<int>(nodos.size());
        nodos.push_back(NodoVista());
        nodos[yo].texto = origen->getTexto();
        nodos[yo].profundidad = profundidad;
        nodos[yo].resaltado = contiene(origen->getTexto(), resaltar);
        if (nodos[yo].resaltado) coincidencias++;
        bool hayAbajo = false;
        for (const NodoArbol* h : origen->getHijos()) {
            nodos[yo].hijos.push_back(static_cast<int>(nodos.size()));
            hayAbajo = copiar(h, profundidad + 1, resaltar) || hayAbajo;
        }
        nodos[yo].abierto = profundidad < 2 || hayAbajo;
        return hayAbajo || nodos[yo].resaltado;
    }

    int ocultosBajo(int v) const {
        int total = 0;
        for (int h : nodos[v].hijos) total += 1 + ocultosBajo(h);
        return total;
    }

    // Ubica los nodos visibles: cada hoja visible ocupa una fila y cada padre queda a la altura
    // del centro de sus hijos. Las columnas son tan anchas como el texto mas largo de ese nivel.
    void ubicar(cairo_t* c) {
        std::vector<double> anchoColumna;
        for (NodoVista& n : nodos) n.visible = false;
        marcarVisibles(0);
        for (NodoVista& n : nodos) {
            if (!n.visible) continue;
            n.ancho = medir(c, n.texto, 13, n.profundidad <= 1) + 22;
            if (static_cast<size_t>(n.profundidad) >= anchoColumna.size()) anchoColumna.resize(n.profundidad + 1, 0);
            anchoColumna[n.profundidad] = std::max(anchoColumna[n.profundidad], n.ancho);
        }
        std::vector<double> xColumna(anchoColumna.size(), 30);
        for (size_t d = 1; d < anchoColumna.size(); d++) xColumna[d] = xColumna[d - 1] + anchoColumna[d - 1] + SEPARACION_COLUMNAS;
        for (NodoVista& n : nodos) if (n.visible) n.x = xColumna[n.profundidad];
        double fila = 0;
        ubicarFilas(0, fila);
    }

    void marcarVisibles(int v) {
        nodos[v].visible = true;
        if (nodos[v].abierto) for (int h : nodos[v].hijos) marcarVisibles(h);
    }

    double ubicarFilas(int v, double& fila) {
        NodoVista& n = nodos[v];
        if (!n.abierto || n.hijos.empty()) {
            n.y = fila++ * SEPARACION_FILAS;
            return n.y;
        }
        double primero = 0, ultimo = 0;
        for (size_t i = 0; i < n.hijos.size(); i++) {
            const double y = ubicarFilas(n.hijos[i], fila);
            if (i == 0) primero = y;
            ultimo = y;
        }
        nodos[v].y = (primero + ultimo) / 2;
        return nodos[v].y;
    }

    void dibujarNodo(cairo_t* c, const NodoVista& n, double ox, double oy) const {
        const double x = ox + n.x, y = oy + n.y;
        Color fondo = BLANCO, borde = FILETE, letra = TINTA;
        if (n.profundidad == 0) { fondo = TINTA; borde = TINTA; letra = BLANCO; }
        else if (n.profundidad == 1) { fondo = AZUL; borde = AZUL; letra = BLANCO; }
        if (n.resaltado) { fondo = RESALTE; borde = ACENTO; letra = TINTA; }

        rectangulo(c, x, y - ALTO_NODO / 2, n.ancho, ALTO_NODO, 4);
        usar(c, fondo);
        cairo_fill_preserve(c);
        usar(c, borde);
        cairo_set_line_width(c, n.resaltado ? 1.8 : 1);
        cairo_stroke(c);
        texto(c, x + 11, y, n.texto, 13, n.profundidad <= 1, letra);
        if (!n.abierto && !n.hijos.empty()) {
            texto(c, x + n.ancho + 6, y, "+" + std::to_string(ocultosBajo(static_cast<int>(&n - &nodos[0]))), 11,
                  false, GRIS);
        }
    }

    // Conector en angulo recto: sale del borde derecho del padre y entra por la izquierda del hijo
    void dibujarConectores(cairo_t* c, double ox, double oy) const {
        usar(c, LINEA);
        cairo_set_line_width(c, 1.2);
        for (const NodoVista& n : nodos) {
            if (!n.visible || !n.abierto || n.hijos.empty()) continue;
            const double xPadre = ox + n.x + n.ancho;
            const double xMedio = xPadre + SEPARACION_COLUMNAS / 2;
            cairo_move_to(c, xPadre, oy + n.y);
            cairo_line_to(c, xMedio, oy + n.y);
            cairo_stroke(c);
            const double arriba = oy + nodos[n.hijos.front()].y, abajo = oy + nodos[n.hijos.back()].y;
            cairo_move_to(c, xMedio, std::min(arriba, oy + n.y));
            cairo_line_to(c, xMedio, std::max(abajo, oy + n.y));
            cairo_stroke(c);
            for (int h : n.hijos) {
                cairo_move_to(c, xMedio, oy + nodos[h].y);
                cairo_line_to(c, ox + nodos[h].x, oy + nodos[h].y);
                cairo_stroke(c);
            }
        }
    }

    double origenX() const { return desplazX; }
    double origenY(double h) const {
        // Si el arbol cabe, se centra en vertical; si no, empieza arriba y se desplaza
        double maximo = 0;
        for (const NodoVista& n : nodos) if (n.visible) maximo = std::max(maximo, n.y);
        const double libre = h - ALTO_TITULO - 30;
        const double base = maximo < libre ? ALTO_TITULO + (libre - maximo) / 2 : ALTO_TITULO + 24;
        return base + desplazY;
    }

    int nodoEn(double x, double y, double ox, double oy) const {
        for (size_t i = 0; i < nodos.size(); i++) {
            const NodoVista& n = nodos[i];
            if (n.visible && x >= ox + n.x && x <= ox + n.x + n.ancho && std::fabs(y - (oy + n.y)) <= ALTO_NODO / 2) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    double ultimoAlto = 760;

public:
    VistaArbol(const ArbolNario& arbol, const std::string& titulo, const std::string& resaltar) : titulo(titulo) {
        copiar(arbol.getRaiz(), 0, resaltar);
        totalNodos = arbol.totalNodos();
        totalHojas = arbol.totalHojas();
        altura = arbol.altura();
    }

    void abrirTodo() { for (NodoVista& n : nodos) n.abierto = true; }

    void dibujar(cairo_t* c, double w, double h) override {
        ultimoAlto = h;
        usar(c, PAPEL);
        cairo_paint(c);
        ubicar(c);
        const double ox = origenX(), oy = origenY(h);

        cairo_save(c);
        cairo_rectangle(c, 0, ALTO_TITULO - 4, w, h - ALTO_TITULO + 4);
        cairo_clip(c);
        dibujarConectores(c, ox, oy);
        for (const NodoVista& n : nodos) if (n.visible) dibujarNodo(c, n, ox, oy);
        cairo_restore(c);

        // Encabezado fijo (no se desplaza con el arbol)
        usar(c, PAPEL);
        cairo_rectangle(c, 0, 0, w, ALTO_TITULO - 8);
        cairo_fill(c);
        texto(c, 28, 30, titulo, 19, true, TINTA, Lado::IZQUIERDA, w - 420);
        std::string datos = std::to_string(totalNodos) + " nodos · " + std::to_string(totalHojas) + " hojas · altura " +
                            std::to_string(altura);
        if (coincidencias > 0) datos += " · " + std::to_string(coincidencias) + " coincidencia(s) resaltada(s)";
        texto(c, 28, 56, datos, 12.5, false, GRIS);
        texto(c, w - 28, 30, "Clic en un nodo: abrir o cerrar", 12, false, GRIS, Lado::DERECHA);
        texto(c, w - 28, 50, "Rueda o arrastrar: mover · A: abrir todo · C: cerrar", 12, false, GRIS, Lado::DERECHA);
        usar(c, FILETE);
        cairo_set_line_width(c, 1);
        cairo_move_to(c, 0, ALTO_TITULO - 8.5);
        cairo_line_to(c, w, ALTO_TITULO - 8.5);
        cairo_stroke(c);
    }

    bool evento(const SDL_Event& e, double x, double y) override {
        switch (e.type) {
            case SDL_MOUSEWHEEL:
                desplazY += e.wheel.y * 60;
                desplazX -= e.wheel.x * 60;
                return true;
            case SDL_MOUSEBUTTONDOWN:
                if (e.button.button != SDL_BUTTON_LEFT) return false;
                arrastrando = true;
                seMovio = false;
                ultimoX = x;
                ultimoY = y;
                return false;
            case SDL_MOUSEMOTION:
                if (!arrastrando) return false;
                if (std::fabs(x - ultimoX) + std::fabs(y - ultimoY) > 3) seMovio = true;
                if (!seMovio) return false;
                desplazX += x - ultimoX;
                desplazY += y - ultimoY;
                ultimoX = x;
                ultimoY = y;
                return true;
            case SDL_MOUSEBUTTONUP: {
                if (e.button.button != SDL_BUTTON_LEFT) return false;
                arrastrando = false;
                if (seMovio) return false;
                const int v = nodoEn(x, y, origenX(), origenY(ultimoAlto));
                if (v < 0 || nodos[v].hijos.empty()) return false;
                nodos[v].abierto = !nodos[v].abierto;
                return true;
            }
            case SDL_KEYDOWN:
                if (e.key.keysym.sym == SDLK_a) { abrirTodo(); return true; }
                if (e.key.keysym.sym == SDLK_c) {
                    for (NodoVista& n : nodos) n.abierto = n.profundidad == 0;
                    desplazX = desplazY = 0;
                    return true;
                }
                if (e.key.keysym.sym == SDLK_HOME) { desplazX = desplazY = 0; return true; }
                return false;
        }
        return false;
    }
};

}

bool VentanaArbol::abrir(const ArbolNario& arbol, const std::string& titulo, const std::string& resaltar) {
    return ProcesoVentana::abrir("ESPE · Árbol n-ario", [&arbol, &titulo, &resaltar] {
        return std::unique_ptr<ContenidoVentana>(new VistaArbol(arbol, titulo, resaltar));
    });
}

bool VentanaArbol::guardarImagen(const ArbolNario& arbol, const std::string& titulo, const std::string& resaltar,
                                 const std::string& archivo, bool todoAbierto) {
    VistaArbol vista(arbol, titulo, resaltar);
    if (todoAbierto) vista.abrirTodo();
    return ProcesoVentana::guardarImagen(vista, archivo);
}
