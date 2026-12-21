#include "Grafo.h"
#include "ColaPrioridad.h"
#include <limits>
#include <algorithm>

const long long Grafo::INFINITO = std::numeric_limits<long long>::max();

// ------------------------------------------------------------------ ResultadoDijkstra

bool ResultadoDijkstra::alcanzable(int destino) const {
    return destino >= 0 && destino < static_cast<int>(distancia.size()) &&
           distancia[destino] != Grafo::INFINITO;
}

std::vector<int> ResultadoDijkstra::caminoHacia(int destino) const {
    std::vector<int> camino;
    if (!alcanzable(destino)) return camino;
    // Se camina hacia atras con 'previo' (destino -> ... -> origen) y luego se invierte
    for (int v = destino; v != -1; v = previo[v]) camino.push_back(v);
    std::reverse(camino.begin(), camino.end());
    return camino;
}

// ------------------------------------------------------------------ Grafo

Grafo::Grafo(bool dirigido) : dirigido(dirigido), indice(31) {}

bool Grafo::posicionValida(int v) const {
    return v >= 0 && v < static_cast<int>(etiquetas.size());
}

int Grafo::agregarVertice(const std::string& etiqueta) {
    const int* existente = indice.buscar(etiqueta);
    if (existente) return *existente;
    const int nuevo = static_cast<int>(etiquetas.size());
    etiquetas.push_back(etiqueta);
    adyacencia.push_back(std::vector<Arista>());
    indice.insertar(etiqueta, nuevo);
    return nuevo;
}

int Grafo::indiceDe(const std::string& etiqueta) const {
    const int* pos = indice.buscar(etiqueta);
    return pos ? *pos : -1;
}

bool Grafo::agregarArista(const std::string& a, const std::string& b, int peso) {
    if (peso <= 0 || a == b) return false;
    const int u = agregarVertice(a);
    const int v = agregarVertice(b);
    if (existeArista(u, v)) return false;
    adyacencia[u].push_back({v, peso});
    if (!dirigido) adyacencia[v].push_back({u, peso});
    return true;
}

void Grafo::quitarDeLista(int desde, int hacia) {
    std::vector<Arista>& lista = adyacencia[desde];
    for (size_t i = 0; i < lista.size(); i++) {
        if (lista[i].destino == hacia) {
            lista.erase(lista.begin() + static_cast<long>(i));
            return;
        }
    }
}

bool Grafo::eliminarArista(const std::string& a, const std::string& b) {
    const int u = indiceDe(a);
    const int v = indiceDe(b);
    if (u < 0 || v < 0 || !existeArista(u, v)) return false;
    quitarDeLista(u, v);
    if (!dirigido) quitarDeLista(v, u);
    return true;
}

bool Grafo::existeArista(int u, int v) const {
    return pesoArista(u, v) != -1;
}

int Grafo::pesoArista(int u, int v) const {
    if (!posicionValida(u) || !posicionValida(v)) return -1;
    for (const Arista& a : adyacencia[u]) {
        if (a.destino == v) return a.peso;
    }
    return -1;
}

size_t Grafo::totalAristas() const {
    size_t total = 0;
    for (const auto& lista : adyacencia) total += lista.size();
    return dirigido ? total : total / 2;
}

// Dijkstra "perezoso": cuando la distancia de un vertice mejora se vuelve a insertar en la
// cola en lugar de modificar la entrada vieja. Las entradas viejas (obsoletas) se reconocen
// al sacarlas porque el vertice ya fue visitado, y simplemente se ignoran.
ResultadoDijkstra Grafo::dijkstra(int origen, bool conTraza) const {
    const size_t n = etiquetas.size();
    ResultadoDijkstra r;
    r.origen = origen;
    r.distancia.assign(n, INFINITO);
    r.previo.assign(n, -1);
    if (!posicionValida(origen)) return r;

    std::vector<bool> visitado(n, false);
    ColaPrioridad<int> cola;
    r.distancia[origen] = 0;
    cola.insertar(origen, 0);

    while (!cola.estaVacia()) {
        long long distanciaU = 0;
        const int u = cola.extraerMinimo(&distanciaU);
        if (visitado[u]) continue;            // entrada obsoleta
        visitado[u] = true;                   // su distancia ya es definitiva

        PasoDijkstra paso{u, distanciaU, {}};
        for (const Arista& arista : adyacencia[u]) {
            const int v = arista.destino;
            if (visitado[v]) continue;
            const long long propuesta = distanciaU + arista.peso;
            const bool mejora = propuesta < r.distancia[v];
            if (conTraza) paso.relajaciones.push_back({v, r.distancia[v], propuesta, mejora});
            if (mejora) {
                r.distancia[v] = propuesta;
                r.previo[v] = u;
                cola.insertar(v, propuesta);
            }
        }
        if (conTraza) r.traza.push_back(paso);
    }
    return r;
}
