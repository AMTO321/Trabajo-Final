#include "EscenaGrafo.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace {

struct Punto { double x, y; };

double cruz(const Punto& o, const Punto& a, const Punto& b) {
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

bool seCruzan(const Punto& a, const Punto& b, const Punto& c, const Punto& d) {
    return cruz(a, b, c) * cruz(a, b, d) < 0 && cruz(c, d, a) * cruz(c, d, b) < 0;
}

double distanciaASegmento(const Punto& p, const Punto& a, const Punto& b) {
    const double dx = b.x - a.x, dy = b.y - a.y;
    const double largo2 = dx * dx + dy * dy;
    double t = largo2 > 0 ? ((p.x - a.x) * dx + (p.y - a.y) * dy) / largo2 : 0;
    t = std::max(0.0, std::min(1.0, t));
    return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}

// Gira el dibujo para que su lado largo quede horizontal y lo estira a un cuadro de 0 a 1
void encuadrar(std::vector<Punto>& p) {
    double mx = 0, my = 0, xx = 0, yy = 0, xy = 0;
    for (const Punto& q : p) { mx += q.x / p.size(); my += q.y / p.size(); }
    for (const Punto& q : p) {
        xx += (q.x - mx) * (q.x - mx); yy += (q.y - my) * (q.y - my); xy += (q.x - mx) * (q.y - my);
    }
    const double giro = -0.5 * std::atan2(2 * xy, xx - yy);
    double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;
    for (Punto& q : p) {
        const double x = (q.x - mx) * std::cos(giro) - (q.y - my) * std::sin(giro);
        const double y = (q.x - mx) * std::sin(giro) + (q.y - my) * std::cos(giro);
        q = {x, y};
        x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y);
    }
    for (Punto& q : p) {
        q.x = x1 - x0 > 1e-9 ? (q.x - x0) / (x1 - x0) : 0.5;
        q.y = y1 - y0 > 1e-9 ? (q.y - y0) / (y1 - y0) : 0.5;
    }
}

// Nota de un dibujo (menos es mejor). Se mide en pixeles de una ventana normal y castiga los
// caminos cruzados y todo lo que se encima: nodos con su nombre, pesos y lineas.
const double ANCHO_DIBUJO = 710, ALTO_DIBUJO = 489;

double notaDelDibujo(const std::vector<Punto>& q, const std::vector<double>& anchoNombre,
                     const std::vector<AristaEscena>& aristas) {
    const size_t n = q.size();
    const double MEDIO_ALTO_NODO = 56, MEDIO_ANCHO_PESO = 34, MEDIO_ALTO_PESO = 15, RADIO_LIBRE = 44;
    std::vector<Punto> p(n), medio(aristas.size());
    for (size_t i = 0; i < n; i++) p[i] = {q[i].x * ANCHO_DIBUJO, q[i].y * ALTO_DIBUJO};
    for (size_t i = 0; i < aristas.size(); i++) {
        medio[i] = {(p[aristas[i].a].x + p[aristas[i].b].x) / 2, (p[aristas[i].a].y + p[aristas[i].b].y) / 2};
    }
    // Cuanto se encima un rectangulo con otro: 0 = separados, 1 = mismo centro
    auto encimado = [](const Punto& a, const Punto& b, double ancho, double alto) {
        const double x = 1 - std::fabs(a.x - b.x) / ancho, y = 1 - std::fabs(a.y - b.y) / alto;
        return x > 0 && y > 0 ? std::min(x, y) + 0.1 : 0.0;
    };

    double nota = 0;
    for (size_t i = 0; i < n; i++) {
        for (size_t j = i + 1; j < n; j++) {
            nota += 12 * encimado(p[i], p[j], (anchoNombre[i] + anchoNombre[j]) / 2 + 8, 2 * MEDIO_ALTO_NODO);
        }
        for (size_t e = 0; e < aristas.size(); e++) {
            nota += 6 * encimado(p[i], medio[e], anchoNombre[i] / 2 + MEDIO_ANCHO_PESO, MEDIO_ALTO_NODO + MEDIO_ALTO_PESO);
            if (static_cast<int>(i) == aristas[e].a || static_cast<int>(i) == aristas[e].b) continue;
            const double d = distanciaASegmento(p[i], p[aristas[e].a], p[aristas[e].b]);
            if (d < RADIO_LIBRE) nota += 5 * (1.2 - d / RADIO_LIBRE);
        }
    }
    for (size_t i = 0; i < aristas.size(); i++) {
        const AristaEscena& e = aristas[i];
        for (size_t j = i + 1; j < aristas.size(); j++) {
            const AristaEscena& f = aristas[j];
            nota += 5 * encimado(medio[i], medio[j], 2 * MEDIO_ANCHO_PESO, 2 * MEDIO_ALTO_PESO);
            if (e.a == f.a || e.a == f.b || e.b == f.a || e.b == f.b) continue;
            if (seCruzan(p[e.a], p[e.b], p[f.a], p[f.b])) nota += 3;
        }
    }
    return nota;
}


}

int EscenaGrafo::agregarNodo(const std::string& codigo, const std::string& nombre, double x, double y) {
    NodoEscena n;
    n.codigo = codigo;
    n.nombre = nombre;
    n.fijo = x >= 0 && y >= 0;
    if (n.fijo) { n.x = x; n.y = y; }
    nodos.push_back(n);
    return static_cast<int>(nodos.size()) - 1;
}

int EscenaGrafo::indiceDe(const std::string& codigo) const {
    for (size_t i = 0; i < nodos.size(); i++) if (nodos[i].codigo == codigo) return static_cast<int>(i);
    return -1;
}

void EscenaGrafo::agregarArista(const std::string& a, const std::string& b, int peso, EstadoArista estado) {
    const int u = indiceDe(a), v = indiceDe(b);
    if (u >= 0 && v >= 0) aristas.push_back({u, v, peso, estado});
}

// Minimiza el "estres" del dibujo (algoritmo SMACOF): la separacion entre dos vertices se
// acerca a su distancia en el grafo. Se prueban varios comienzos (con semilla fija, para que
// el mapa salga siempre igual) y se queda el que tiene menos cruces y menos encimados.
int EscenaGrafo::pesoEntre(int u, int v) const {
    for (const AristaEscena& a : aristas) {
        if (a.estado != EstadoArista::CERRADA && ((a.a == u && a.b == v) || (a.a == v && a.b == u))) return a.peso;
    }
    return -1;
}

void EscenaGrafo::calcularPosiciones() {
    const size_t n = nodos.size();
    if (n == 0) return;
    bool todosFijos = true;
    for (const NodoEscena& nodo : nodos) todosFijos = todosFijos && nodo.fijo;
    if (todosFijos) return;
    if (n == 1) { nodos[0].x = nodos[0].y = 0.5; return; }

    Grafo g;
    for (const NodoEscena& nodo : nodos) g.agregarVertice(nodo.codigo);
    for (const AristaEscena& a : aristas) g.agregarArista(nodos[a.a].codigo, nodos[a.b].codigo, a.peso);

    std::vector<std::vector<double>> meta(n, std::vector<double>(n, 0));
    double mayor = 1;
    for (size_t i = 0; i < n; i++) {
        const ResultadoDijkstra r = g.dijkstra(static_cast<int>(i));
        for (size_t j = 0; j < n; j++) {
            // La potencia acerca los caminos largos a los cortos y deja sitio para los pesos
            meta[i][j] = r.alcanzable(static_cast<int>(j)) ? std::pow(static_cast<double>(r.distancia[j]), 0.6) : -1;
            mayor = std::max(mayor, meta[i][j]);
        }
    }
    for (auto& fila : meta) for (double& m : fila) if (m < 0) m = mayor * 0.8;   // sin camino: lejos

    const int INTENTOS = 300, VUELTAS = 120;
    std::mt19937 azar(7);
    std::uniform_real_distribution<double> lugar(0, mayor);
    std::vector<double> anchoNombre;
    for (const NodoEscena& nodo : nodos) anchoNombre.push_back(std::max(80.0, nodo.nombre.size() * 6.5));
    std::vector<Punto> mejor;
    double mejorNota = 1e18;
    for (int intento = 0; intento < INTENTOS; intento++) {
        std::vector<Punto> p(n);
        for (Punto& q : p) { q.x = lugar(azar); q.y = lugar(azar); }
        for (int vuelta = 0; vuelta < VUELTAS; vuelta++) {
            std::vector<Punto> nuevo(n);
            for (size_t i = 0; i < n; i++) {
                double sx = 0, sy = 0, pesos = 0;
                for (size_t j = 0; j < n; j++) {
                    if (i == j) continue;
                    const double d = std::max(1e-6, std::hypot(p[i].x - p[j].x, p[i].y - p[j].y));
                    const double w = 1.0 / (meta[i][j] * meta[i][j]);
                    sx += w * (p[j].x + meta[i][j] * (p[i].x - p[j].x) / d);
                    sy += w * (p[j].y + meta[i][j] * (p[i].y - p[j].y) / d);
                    pesos += w;
                }
                nuevo[i] = {sx / pesos, sy / pesos};
            }
            p = nuevo;
        }
        encuadrar(p);

        const double nota = notaDelDibujo(p, anchoNombre, aristas);
        if (nota < mejorNota) { mejorNota = nota; mejor = p; }
    }

    // Ajuste fino: se mueve un vertice un poco y solo se acepta si el dibujo queda mas claro
    const int RETOQUES = 12000;
    std::uniform_real_distribution<double> unidad(-1, 1);
    for (int i = 0; i < RETOQUES && mejorNota > 0; i++) {
        const size_t v = azar() % n;
        const double tamanio = 0.15 * (1 - static_cast<double>(i) / RETOQUES) + 0.01;
        const Punto antes = mejor[v];
        mejor[v].x = std::max(0.0, std::min(1.0, antes.x + tamanio * unidad(azar)));
        mejor[v].y = std::max(0.0, std::min(1.0, antes.y + tamanio * unidad(azar)));
        const double nota = notaDelDibujo(mejor, anchoNombre, aristas);
        if (nota < mejorNota) mejorNota = nota;
        else mejor[v] = antes;
    }
    for (size_t i = 0; i < n; i++) { nodos[i].x = mejor[i].x; nodos[i].y = mejor[i].y; }
}

void EscenaGrafo::calcularRuta(const std::string& desde, const std::string& hasta) {
    origen = indiceDe(desde);
    destino = indiceDe(hasta);

    Grafo g;
    for (const NodoEscena& n : nodos) g.agregarVertice(n.codigo);
    for (const AristaEscena& a : aristas) {
        if (a.estado != EstadoArista::CERRADA) g.agregarArista(nodos[a.a].codigo, nodos[a.b].codigo, a.peso);
    }
    const ResultadoDijkstra r = g.dijkstra(origen);
    distancia = r.distancia;
    ruta = r.caminoHacia(destino);
}
