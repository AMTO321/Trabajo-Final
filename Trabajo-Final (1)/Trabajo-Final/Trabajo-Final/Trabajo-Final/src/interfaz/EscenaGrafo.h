#ifndef ESCENAGRAFO_H
#define ESCENAGRAFO_H

#include <string>
#include <vector>
#include "Grafo.h"

struct NodoEscena {
    std::string codigo;
    std::string nombre;
    double x = 0;      // posicion en el dibujo, de 0 a 1
    double y = 0;
    bool fijo = false;   // true si la posicion viene del archivo (plano real del campus)
};

enum class EstadoArista { NORMAL, NUEVA, CERRADA };

struct AristaEscena {
    int a;
    int b;
    int peso;
    EstadoArista estado;
};

// Todo lo que la ventana necesita para dibujar: el grafo, donde va cada vertice y la ruta
// mas corta. No depende de ninguna libreria grafica.
class EscenaGrafo {
public:
    std::string titulo;
    std::vector<NodoEscena> nodos;
    std::vector<AristaEscena> aristas;
    int origen = -1;
    int destino = -1;
    std::vector<int> ruta;              // vertices de la ruta mas corta (vacia si no hay camino)
    std::vector<long long> distancia;   // distancia minima desde el origen a cada vertice
    int minutos = 0;                    // caminando, lo calcula quien arma la escena

    // x, y entre 0 y 1; si se omiten el vertice se coloca solo
    int agregarNodo(const std::string& codigo, const std::string& nombre, double x = -1, double y = -1);
    int indiceDe(const std::string& codigo) const;
    void agregarArista(const std::string& a, const std::string& b, int peso, EstadoArista estado = EstadoArista::NORMAL);
    int pesoEntre(int u, int v) const;   // -1 si no hay arista abierta

    // Si algun vertice no tiene posicion fija, coloca todos: los que estan mas lejos en
    // metros quedan mas lejos en el dibujo.
    void calcularPosiciones();
    // Ejecuta Dijkstra (sin las aristas CERRADAS) y guarda la ruta y las distancias.
    void calcularRuta(const std::string& desde, const std::string& hasta);
};

#endif
