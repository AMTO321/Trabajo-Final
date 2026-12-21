#include "Menu.h"
#include "Entrada.h"
#include "Pantalla.h"
#include "Texto.h"
#include <algorithm>
#include <iostream>

Menu::Menu(const std::string& titulo, const std::string& descripcion)
    : titulo(titulo), descripcion(descripcion), idSalida(-1), textoSalida("Volver"), siguienteId(1000) {}

Menu& Menu::seccion(const std::string& nombre) {
    elementos.push_back({0, nombre, "", nullptr, true, false});
    return *this;
}

Menu& Menu::agregar(int id, const std::string& texto, const std::string& detalle) {
    elementos.push_back({id, texto, detalle, nullptr, false, false});
    return *this;
}

Menu& Menu::agregar(const std::string& texto, const std::string& detalle, Accion accion) {
    elementos.push_back({siguienteId++, texto, detalle, accion, false, true});
    return *this;
}

Menu& Menu::submenu(const std::string& texto, const std::string& detalle, Accion abrir) {
    elementos.push_back({siguienteId++, texto, detalle, abrir, false, false});
    return *this;
}

Menu& Menu::salida(const std::string& texto, int id) {
    textoSalida = texto;
    idSalida = id;
    return *this;
}

Menu& Menu::conPortada(Accion dibujarPortada) {
    portada = dibujarPortada;
    return *this;
}

std::vector<const Menu::Elemento*> Menu::opciones() const {
    std::vector<const Elemento*> lista;
    for (const Elemento& e : elementos) if (!e.esSeccion) lista.push_back(&e);
    return lista;
}

// Menu sencillo de consola (las secciones no se imprimen):
//
//     MENU DE ADMINISTRADOR
//
//     1. agregar profesor
//     2. eliminar profesor
//     0. Volver al inicio
void Menu::dibujar() const {
    std::cout << "\n  " << Texto::titulo(titulo) << "\n\n";

    int numero = 1;
    for (const Elemento& e : elementos) {
        if (e.esSeccion) continue;
        std::cout << "  " << numero++ << ". " << e.texto << "\n";
    }
    std::cout << "  0. " << textoSalida << "\n\n";
}

int Menu::mostrar() const {
    const std::vector<const Elemento*> lista = opciones();
    Pantalla::limpiar();
    Pantalla::encabezado();
    if (portada) portada();
    dibujar();
    const int elegido = Entrada::leerEntero("Seleccione una opción: ", 0, static_cast<int>(lista.size()));
    return elegido == 0 ? idSalida : lista[elegido - 1]->id;
}

void Menu::ejecutar() {
    Seccion seccion(titulo);
    while (true) {
        const int id = mostrar();
        if (id == idSalida) return;
        for (const Elemento& e : elementos) {
            if (!e.esSeccion && e.id == id && e.accion) {
                if (e.pausar) {
                    Pantalla::limpiar();
                    Pantalla::encabezado();
                }
                e.accion();
                if (e.pausar) Pantalla::pausa();
                break;
            }
        }
    }
}
