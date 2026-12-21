#include "Pantalla.h"
#include "Texto.h"
#include <iostream>

bool Pantalla::interactiva = false;
std::vector<std::string> Pantalla::ruta;
std::function<std::string()> Pantalla::estado;

namespace {
const std::string SANGRIA = "  ";
}

void Pantalla::configurar(bool modoInteractivo) { interactiva = modoInteractivo; }
bool Pantalla::esInteractiva() { return interactiva; }
void Pantalla::fijarEstado(std::function<std::string()> proveedor) { estado = proveedor; }

void Pantalla::entrar(const std::string& seccion) { ruta.push_back(seccion); }
void Pantalla::salir() { if (!ruta.empty()) ruta.pop_back(); }

void Pantalla::limpiar() {
    if (interactiva) std::cout << "\033[2J\033[3J\033[H" << std::flush;
}

void Pantalla::pausa() {
    if (!interactiva) return;
    std::cout << "\nPresione ENTER para continuar...";
    std::string descartar;
    std::getline(std::cin, descartar);
}

// Primera linea de la pantalla: la fecha y hora del sistema
void Pantalla::encabezado() {
    if (!interactiva || !estado) return;
    std::cout << estado() << "\n";
}

void Pantalla::titulo(const std::string& texto, const std::string& subtitulo) {
    std::cout << "\n--- " << Texto::titulo(texto) << " ---\n";
    if (!subtitulo.empty()) std::cout << subtitulo << "\n";
}

void Pantalla::subtitulo(const std::string& texto) {
    std::cout << "\n" << texto << "\n";
}

void Pantalla::mensaje(const std::string& prefijo, Tono tono, const std::string& texto) {
    (void)tono;
    std::cout << SANGRIA << prefijo << texto << "\n";
}

void Pantalla::exito(const std::string& texto) { mensaje("", Tono::VERDE, texto); }
void Pantalla::error(const std::string& texto) { mensaje("Error: ", Tono::ROJO, texto); }
void Pantalla::aviso(const std::string& texto) { mensaje("Aviso: ", Tono::AMARILLO, texto); }
void Pantalla::info(const std::string& texto)  { mensaje("", Tono::ACUA, texto); }

void Pantalla::parrafo(const std::string& texto) {
    std::cout << texto << "\n";
}

void Pantalla::dato(const std::string& etiqueta, const std::string& valor) {
    std::cout << SANGRIA << etiqueta << ": " << valor << "\n";
}

void Pantalla::separador() {
    std::cout << std::string(40, '-') << "\n";
}

void Pantalla::lineaEnBlanco() { std::cout << "\n"; }

void Pantalla::caja(const std::string& titulo, const std::vector<std::string>& lineas, Tono tono) {
    (void)tono;
    std::cout << titulo << ":\n";
    for (const std::string& l : lineas) std::cout << SANGRIA << l << "\n";
}

// Docentes: 10 | Cursos: 16 | Materias: 7
void Pantalla::tarjetas(const std::vector<std::pair<std::string, std::string>>& datos) {
    for (size_t i = 0; i < datos.size(); i++) {
        std::cout << (i ? " | " : "") << datos[i].first << ": " << datos[i].second;
    }
    if (!datos.empty()) std::cout << "\n";
}

std::string Pantalla::barra(double proporcion, size_t columnas, Tono tono) {
    (void)tono;
    if (proporcion < 0) proporcion = 0;
    if (proporcion > 1) proporcion = 1;
    const size_t llenas = static_cast<size_t>(proporcion * columnas + 0.5);
    return "[" + std::string(llenas, '#') + std::string(columnas - llenas, '.') + "]";
}
