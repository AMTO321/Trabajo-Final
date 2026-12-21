#ifndef GRAFO_H
#define GRAFO_H

#include <string>
#include <vector>
#include "TablaHash.h"

// Arista de la lista de adyacencia: hacia que vertice va y cuanto "cuesta" recorrerla.
struct Arista {
    int destino;
    int peso;
};

// Un intento de mejorar la distancia de un vecino durante Dijkstra (una "relajacion").
struct Relajacion {
    int vecino;
    long long distanciaAnterior;   // Grafo::INFINITO si aun no se conocia
    long long distanciaPropuesta;  // distancia del vertice actual + peso de la arista
    bool mejora;                   // true si la propuesta fue menor y se acepto
};

// Lo que hace Dijkstra cada vez que saca un vertice de la cola de prioridad.
struct PasoDijkstra {
    int vertice;
    long long distancia;
    std::vector<Relajacion> relajaciones;
};

// Resultado de Dijkstra desde un origen: distancia minima a cada vertice y, para
// reconstruir los caminos, el vertice previo de cada uno en el camino mas corto.
struct ResultadoDijkstra {
    int origen = -1;
    std::vector<long long> distancia;
    std::vector<int> previo;
    std::vector<PasoDijkstra> traza;   // solo se llena si se pide (modo paso a paso)

    bool alcanzable(int destino) const;
    // Vertices del camino mas corto origen -> destino (vacio si no hay camino)
    std::vector<int> caminoHacia(int destino) const;
};

// Grafo ponderado con lista de adyacencia.
// Cada vertice se identifica por una etiqueta de texto y la tabla hash 'indice'
// traduce etiqueta -> posicion en O(1).
// Por defecto es NO dirigido: agregar la arista a-b agrega tambien b-a.
class Grafo {
private:
    bool dirigido;
    std::vector<std::string> etiquetas;
    std::vector<std::vector<Arista>> adyacencia;
    TablaHash<int> indice;

    bool posicionValida(int v) const;
    void quitarDeLista(int desde, int hacia);

public:
    static const long long INFINITO;

    explicit Grafo(bool dirigido = false);

    // Devuelve el indice del vertice (lo crea si no existe)
    int agregarVertice(const std::string& etiqueta);
    int indiceDe(const std::string& etiqueta) const;     // -1 si no existe

    // false si el peso no es positivo, si a == b o si la arista ya existe
    bool agregarArista(const std::string& a, const std::string& b, int peso = 1);
    bool eliminarArista(const std::string& a, const std::string& b);
    bool existeArista(int u, int v) const;
    int pesoArista(int u, int v) const;                   // -1 si no existe

    size_t totalVertices() const { return etiquetas.size(); }
    size_t totalAristas() const;
    bool esDirigido() const { return dirigido; }
    const std::string& etiqueta(int v) const { return etiquetas.at(v); }
    const std::vector<Arista>& vecinos(int v) const { return adyacencia.at(v); }

    // Algoritmo de Dijkstra con cola de prioridad (monticulo binario): O((V + E) log V).
    // Requiere pesos positivos. Si 'conTraza' es true, guarda cada paso en el resultado.
    ResultadoDijkstra dijkstra(int origen, bool conTraza = false) const;
};

#endif
