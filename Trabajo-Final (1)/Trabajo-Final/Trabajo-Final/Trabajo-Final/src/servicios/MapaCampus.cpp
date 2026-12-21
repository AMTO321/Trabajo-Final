#include "MapaCampus.h"
#include "validacion.h"
#include "Ordenamiento.h"
#include <fstream>

bool MapaCampus::validarCodigo(const std::string& codigo) {
    if (codigo.size() < 2 || codigo.size() > 5) return false;
    for (char c : codigo) {
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return false;
    }
    return true;
}

bool MapaCampus::validarMetros(int metros) {
    return metros >= METROS_MINIMOS && metros <= METROS_MAXIMOS;
}

bool MapaCampus::tieneAulas(const std::string& codigo) {
    static const char* CON_AULAS[] = {"BQA", "BQB", "BQC", "BQD", "BQG", "BQH", "LAB"};
    for (const char* c : CON_AULAS) if (codigo == c) return true;
    return false;
}

int MapaCampus::minutosCaminando(int metros) {
    if (metros <= 0) return 0;
    return (metros + METROS_POR_MINUTO - 1) / METROS_POR_MINUTO;
}

int MapaCampus::cargar(const std::string& archivo) {
    std::ifstream entrada(archivo);
    if (!entrada.is_open()) return 0;

    // Primero se guardan los caminos y se agregan al final, asi el archivo puede
    // nombrar un lugar antes de declararlo.
    std::vector<std::vector<std::string>> caminosPendientes;
    std::string linea;
    int invalidas = 0;
    while (std::getline(entrada, linea)) {
        linea = Validacion::trim(linea);
        if (linea.empty() || linea[0] == '#') continue;
        std::vector<std::string> c = Validacion::dividir(linea, ',');
        if (c.size() == 3 && c[0] == "P") {
            if (!agregarPunto(c[1], c[2])) invalidas++;
        } else if (c.size() == 5 && c[0] == "P") {
            const bool numeros = Validacion::soloNumeros(c[3]) && Validacion::soloNumeros(c[4]) &&
                                 c[3].size() <= 3 && c[4].size() <= 3;
            if (!numeros || !agregarPunto(c[1], c[2], std::stoi(c[3]), std::stoi(c[4]))) invalidas++;
        } else if (c.size() == 4 && c[0] == "C") {
            caminosPendientes.push_back(c);
        } else {
            invalidas++;
        }
    }
    for (const auto& c : caminosPendientes) {
        if (!Validacion::soloNumeros(c[3]) || c[3].size() > 5 ||
            agregarCamino(c[1], c[2], std::stoi(c[3])) != ResultadoCamino::AGREGADO) {
            invalidas++;
        }
    }
    return invalidas;
}

bool MapaCampus::guardar(const std::string& archivo) const {
    std::ofstream salida(archivo);
    if (!salida.is_open()) return false;
    salida << "# Mapa del campus ESPE Sangolqui (distancias aproximadas, editables)\n"
           << "# P,codigo,nombre,x,y       -> lugar del campus (vertice) y su posicion en el plano (0-100)\n"
           << "# C,origen,destino,metros   -> camino directo (arista con peso)\n";
    for (const PuntoCampus& p : puntos) {
        salida << "P," << p.codigo << "," << p.nombre;
        if (p.x >= 0) salida << "," << p.x << "," << p.y;
        salida << "\n";
    }
    for (const Tramo& t : caminos()) salida << "C," << t.desde << "," << t.hasta << "," << t.metros << "\n";
    return true;
}

bool MapaCampus::agregarPunto(const std::string& codigo, const std::string& nombre, int x, int y) {
    if (!validarCodigo(codigo) || !Validacion::validarTextoLibre(nombre, 3, 40) || existePunto(codigo)) {
        return false;
    }
    const bool sinPosicion = x == -1 && y == -1;
    if (!sinPosicion && (x < 0 || x > 100 || y < 0 || y > 100)) return false;
    grafo.agregarVertice(codigo);
    puntos.push_back({codigo, nombre, x, y});
    return true;
}

std::string MapaCampus::nombreDe(const std::string& codigo) const {
    const int v = vertice(codigo);
    return v >= 0 ? puntos[v].nombre : "";
}

ResultadoCamino MapaCampus::agregarCamino(const std::string& a, const std::string& b, int metros) {
    if (!existePunto(a) || !existePunto(b)) return ResultadoCamino::PUNTO_INEXISTENTE;
    if (a == b) return ResultadoCamino::MISMO_PUNTO;
    if (!validarMetros(metros)) return ResultadoCamino::METROS_INVALIDOS;
    if (!grafo.agregarArista(a, b, metros)) return ResultadoCamino::YA_EXISTE;
    return ResultadoCamino::AGREGADO;
}

bool MapaCampus::eliminarCamino(const std::string& a, const std::string& b) {
    return grafo.eliminarArista(a, b);
}

int MapaCampus::metrosDirectos(const std::string& a, const std::string& b) const {
    return grafo.pesoArista(vertice(a), vertice(b));
}

// Cada camino aparece una sola vez (el grafo no dirigido lo guarda en ambos sentidos)
std::vector<Tramo> MapaCampus::caminos() const {
    std::vector<Tramo> lista;
    for (size_t u = 0; u < puntos.size(); u++) {
        for (const Arista& a : grafo.vecinos(static_cast<int>(u))) {
            if (static_cast<size_t>(a.destino) > u) {
                lista.push_back({puntos[u].codigo, puntos[a.destino].codigo, a.peso});
            }
        }
    }
    // Orden fijo (por codigos) para que la lista no dependa del orden de insercion
    Ordenamiento::quickSort(lista, [](const Tramo& x, const Tramo& y) {
        if (x.desde != y.desde) return x.desde < y.desde;
        return x.hasta < y.hasta;
    });
    return lista;
}

std::vector<Tramo> MapaCampus::caminosDesde(const std::string& codigo) const {
    std::vector<Tramo> lista;
    const int v = vertice(codigo);
    if (v < 0) return lista;
    for (const Arista& a : grafo.vecinos(v)) lista.push_back({codigo, puntos[a.destino].codigo, a.peso});
    return lista;
}

ResultadoDijkstra MapaCampus::distanciasDesde(const std::string& origen, bool conTraza) const {
    return grafo.dijkstra(vertice(origen), conTraza);
}

RutaCampus MapaCampus::rutaDesdeResultado(const ResultadoDijkstra& r, const std::string& destino) const {
    RutaCampus ruta;
    const std::vector<int> camino = r.caminoHacia(vertice(destino));
    if (camino.empty()) return ruta;

    ruta.existe = true;
    for (size_t i = 0; i < camino.size(); i++) {
        ruta.codigos.push_back(puntos[camino[i]].codigo);
        if (i > 0) ruta.metrosPorTramo.push_back(grafo.pesoArista(camino[i - 1], camino[i]));
    }
    ruta.metrosTotales = static_cast<int>(r.distancia[camino.back()]);
    ruta.minutos = minutosCaminando(ruta.metrosTotales);
    return ruta;
}

RutaCampus MapaCampus::ruta(const std::string& origen, const std::string& destino) const {
    if (!existePunto(origen) || !existePunto(destino)) return RutaCampus();
    return rutaDesdeResultado(distanciasDesde(origen), destino);
}
