// Grafo del campus y Dijkstra.
//
// El campus es un grafo ponderado no dirigido: vertices = lugares, aristas = caminos y
// peso = metros. Dijkstra da la ruta mas corta para caminar entre dos lugares. Cada opcion
// abre una ventana (VentanaGrafo) con el plano y la ruta mas corta pintada.
#include "controlador.h"
#include "Entrada.h"
#include "Menu.h"
#include "Pantalla.h"
#include "Texto.h"
#include "VentanaGrafo.h"
#include <iostream>

namespace {
std::string metros(long long m) { return Texto::numeroConMiles(m) + " m"; }
}

// =====================================================================================
//  Menu
// =====================================================================================

void Controlador::menuGrafos() {
    Menu menu("Grafos con Dijkstra", "El campus es un grafo con pesos en metros. Cada opción abre el plano con la "
                                   "ruta más corta pintada.");
    menu.seccion("Mapa segun nosotros  · grafo ")
        .agregar("Ruta más corta entre dos lugares", "Dijkstra ", [this] { verRutaMasCorta(); })
        .salida("Volver");
    menu.ejecutar();
}

// =====================================================================================
//  Ventana y texto de una ruta
// =====================================================================================

// Abre la ventana con el mapa y Dijkstra de 'origen' a 'destino'. Los caminos 'nuevos' se
// resaltan y los 'cerrados' se dibujan tachados, aunque ya no esten en el grafo.
void Controlador::mostrarGrafo(const std::string& titulo, const std::string& origen, const std::string& destino,
                               const std::vector<Tramo>& nuevos, const std::vector<Tramo>& cerrados) const {
    if (!Pantalla::esInteractiva()) return;      // pruebas o entrada redirigida: sin ventanas

    EscenaGrafo escena;
    escena.titulo = titulo;
    for (const PuntoCampus& p : campus.getPuntos()) {
        if (p.x >= 0) escena.agregarNodo(p.codigo, p.nombre, p.x / 100.0, p.y / 100.0);
        else escena.agregarNodo(p.codigo, p.nombre);
    }
    for (const Tramo& t : campus.caminos()) {
        bool esNuevo = false;
        for (const Tramo& n : nuevos) {
            if ((n.desde == t.desde && n.hasta == t.hasta) || (n.desde == t.hasta && n.hasta == t.desde)) esNuevo = true;
        }
        escena.agregarArista(t.desde, t.hasta, t.metros, esNuevo ? EstadoArista::NUEVA : EstadoArista::NORMAL);
    }
    for (const Tramo& t : cerrados) escena.agregarArista(t.desde, t.hasta, t.metros, EstadoArista::CERRADA);

    escena.minutos = campus.ruta(origen, destino).minutos;
    escena.calcularPosiciones();
    escena.calcularRuta(origen, destino);

    Pantalla::lineaEnBlanco();
    if (VentanaGrafo::abrir(escena)) {
        Pantalla::info("Plano abierto en otra ventana (Esc la cierra).");
    } else {
        Pantalla::aviso("No se pudo abrir la ventana gráfica. Ejecute el programa desde una sesión de escritorio.");
    }
}

void Controlador::imprimirRuta(const RutaCampus& ruta) const {
    long long acumulado = 0;
    for (size_t i = 0; i < ruta.codigos.size(); i++) {
        const std::string& codigo = ruta.codigos[i];
        const bool extremo = (i == 0 || i + 1 == ruta.codigos.size());
        const std::string punto = Estilo::negrita(extremo ? "*" : "-", extremo ? Tono::NARANJA : Tono::AZUL);
        std::cout << "    " << punto << " " << Estilo::negrita(Texto::ajustar(codigo, 5), Tono::AMARILLO)
                  << Texto::ajustar(campus.nombreDe(codigo), 26)
                  << Estilo::tenue(Texto::ajustar(metros(acumulado), 9, Alineacion::DERECHA)) << "\n";
        if (i + 1 < ruta.codigos.size()) {
            const int tramo = ruta.metrosPorTramo[i];
            acumulado += tramo;
            std::cout << "    " << "|" << "     "
                      << Estilo::pintar("  " + metros(tramo) + "  · " +
                                        std::to_string(MapaCampus::minutosCaminando(tramo)) + " min", Tono::ACUA)
                      << "\n";
        }
    }
}

// =====================================================================================
//  Opciones del menu
// =====================================================================================

void Controlador::verRutaMasCorta() {
    Pantalla::titulo("Ruta más corta entre dos lugares (Dijkstra)");
    std::string origen, destino;
    if (!seleccionarDosPuntos("Origen", "Destino", origen, destino)) return;
    if (origen == destino) {
        Pantalla::aviso("El origen y el destino son el mismo lugar: la distancia es 0 m.");
        return;
    }

    const RutaCampus r = campus.ruta(origen, destino);
    Pantalla::subtitulo(campus.nombreDe(origen) + "  →  " + campus.nombreDe(destino));
    if (!r.existe) {
        Pantalla::error("No existe ningún camino entre esos lugares.");
        mostrarGrafo("Sin camino: " + campus.nombreDe(origen) + " → " + campus.nombreDe(destino), origen, destino);
        return;
    }
    imprimirRuta(r);
    Pantalla::lineaEnBlanco();
    Pantalla::dato("Distancia total", Estilo::negrita(metros(r.metrosTotales), Tono::VERDE));
    Pantalla::dato("Tiempo caminando", "≈ " + std::to_string(r.minutos) + " min (" +
                   std::to_string(MapaCampus::METROS_POR_MINUTO) + " m/min)");
    Pantalla::dato("Tramos", std::to_string(r.metrosPorTramo.size()));
    const int directo = campus.metrosDirectos(origen, destino);
    Pantalla::dato("Camino directo", directo > 0 ? metros(directo) + (directo > r.metrosTotales ? " (más largo)" : "")
                                                 : "no existe");
    mostrarGrafo("Ruta más corta: " + campus.nombreDe(origen) + " → " + campus.nombreDe(destino), origen, destino);
}
