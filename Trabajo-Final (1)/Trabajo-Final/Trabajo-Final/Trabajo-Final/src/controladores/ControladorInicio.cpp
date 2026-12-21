// Pantalla de inicio: panel con cifras del sistema y menu principal.
#include "controlador.h"
#include "Menu.h"
#include "Pantalla.h"
#include "Reloj.h"
#include <iostream>

void Controlador::mostrarPortada() {
    Pantalla::lineaEnBlanco();
    const Instante t = Reloj::ahora();
    const size_t marcadosHoy = registros.contar([&t](const RegistroAsistencia& r) {
        return r.getFecha() == t.fecha && r.getTipo() == "ENTRADA";
    });
    Pantalla::tarjetas({
        {"profesores", std::to_string(profesores.getTamanio())},
        {"Cursos ", std::to_string(cursos.getTamanio())},
        {"Materias", std::to_string(materias.getTamanio())},
        {"Entradas hoy", std::to_string(marcadosHoy)},
        {"Campus", std::to_string(campus.getPuntos().size())},
    });
}

void Controlador::iniciar() {
    Pantalla::fijarEstado([this] { return textoReloj(); });

    Menu menu("Inicio", "");
    menu.conPortada([this] { mostrarPortada(); })
        .seccion("menu  ")
        .submenu("Búsquedas y ordenamientos", " ", [this] { menuEstructuras(); })
        .submenu("menu de admin", "", [this] { menuAdmin(); })
        .submenu("menu del profesor", "", [this] { menuProfesor(); })
        .salida("Salir del sistema");
    menu.ejecutar();

    Pantalla::limpiar();
    std::cout << "\n";
    Pantalla::exito("Sesión finalizada. ¡Hasta pronto!");
    std::cout << "\n";
}
