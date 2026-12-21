#ifndef MAPACAMPUS_H
#define MAPACAMPUS_H

#include <string>
#include <vector>
#include "Grafo.h"

// Un lugar del campus (bloque, biblioteca, entrada...). Es un VERTICE del grafo.
struct PuntoCampus {
    std::string codigo;   // BQA, BIB, ENT...
    std::string nombre;   // Bloque A, Biblioteca...
    int x = -1;           // posicion en el plano, de 0 (oeste/norte) a 100 (este/sur); -1 = sin posicion
    int y = -1;
};

// Un camino directo entre dos lugares. Es una ARISTA con peso = metros.
struct Tramo {
    std::string desde;
    std::string hasta;
    int metros;
};

// Ruta mas corta entre dos lugares, calculada con Dijkstra.
struct RutaCampus {
    bool existe = false;
    std::vector<std::string> codigos;   // lugares en orden, del origen al destino
    std::vector<int> metrosPorTramo;    // codigos.size() - 1 valores
    int metrosTotales = 0;
    int minutos = 0;                    // caminando
};

enum class ResultadoCamino { AGREGADO, PUNTO_INEXISTENTE, MISMO_PUNTO, METROS_INVALIDOS, YA_EXISTE };

// Mapa del campus como GRAFO PONDERADO NO DIRIGIDO.
//   Vertices = lugares del campus, aristas = caminos, peso = distancia en metros.
// Con Dijkstra se obtiene la ruta mas corta entre dos lugares y el tiempo caminando.
//
// Archivo campus.txt (las lineas que empiezan con # son comentarios):
//   P,codigo,nombre[,x,y]     un lugar; x e y (0-100) lo ubican en el plano del campus
//   C,origen,destino,metros   un camino entre dos lugares
class MapaCampus {
private:
    Grafo grafo;
    std::vector<PuntoCampus> puntos;   // puntos[i] es el vertice i del grafo

    int vertice(const std::string& codigo) const { return grafo.indiceDe(codigo); }

public:
    // 75 m/min = 1.25 m/s = 4.5 km/h. Las mediciones de marcha comoda en adultos sanos de 20 a 59
    // anios dan 1.3 a 1.4 m/s (Bohannon 1997; Bohannon y Andrews 2011); se toma un valor un poco
    // menor, como el 1.2 m/s que usan los manuales de transito para peatones, por escaleras,
    // gente en los pasillos y cruces. Los minutos se redondean hacia arriba.
    static const int METROS_POR_MINUTO = 75;
    static const int METROS_MINIMOS = 1;
    static const int METROS_MAXIMOS = 3000;

    static bool validarCodigo(const std::string& codigo);    // 2 a 5 letras mayusculas o digitos
    static bool validarMetros(int metros);
    static bool tieneAulas(const std::string& codigo);        // bloques A, B, C, D, G, H y laboratorios
    static int minutosCaminando(int metros);                  // redondea hacia arriba

    // Devuelve cuantas lineas invalidas se ignoraron
    int cargar(const std::string& archivo);
    bool guardar(const std::string& archivo) const;

    bool agregarPunto(const std::string& codigo, const std::string& nombre, int x = -1, int y = -1);
    bool existePunto(const std::string& codigo) const { return vertice(codigo) >= 0; }
    std::string nombreDe(const std::string& codigo) const;
    const std::vector<PuntoCampus>& getPuntos() const { return puntos; }
    bool estaVacio() const { return puntos.empty(); }

    ResultadoCamino agregarCamino(const std::string& a, const std::string& b, int metros);
    bool eliminarCamino(const std::string& a, const std::string& b);
    int metrosDirectos(const std::string& a, const std::string& b) const;   // -1 si no hay camino directo
    std::vector<Tramo> caminos() const;                       // ordenados por codigo
    std::vector<Tramo> caminosDesde(const std::string& codigo) const;

    // Dijkstra
    RutaCampus ruta(const std::string& origen, const std::string& destino) const;
    ResultadoDijkstra distanciasDesde(const std::string& origen, bool conTraza = false) const;
    RutaCampus rutaDesdeResultado(const ResultadoDijkstra& r, const std::string& destino) const;

    const Grafo& getGrafo() const { return grafo; }
};

#endif
