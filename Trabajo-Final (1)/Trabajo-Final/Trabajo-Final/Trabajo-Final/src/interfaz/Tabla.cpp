#include "Tabla.h"

namespace {
const size_t ANCHO_MAXIMO_POR_DEFECTO = 40;
const std::string SANGRIA = "  ";
}

Tabla::Tabla(const std::vector<std::string>& titulos) {
    for (const std::string& t : titulos) columnas.push_back({t, Alineacion::IZQUIERDA, ANCHO_MAXIMO_POR_DEFECTO});
}

Tabla& Tabla::alinear(size_t columna, Alineacion alineacion) {
    if (columna < columnas.size()) columnas[columna].alineacion = alineacion;
    return *this;
}

Tabla& Tabla::limitar(size_t columna, size_t anchoMaximo) {
    if (columna < columnas.size() && anchoMaximo >= 3) columnas[columna].anchoMaximo = anchoMaximo;
    return *this;
}

void Tabla::agregarFila(const std::vector<std::string>& celdas) {
    std::vector<std::string> fila = celdas;
    fila.resize(columnas.size());
    filas.push_back(fila);
}

void Tabla::agregarSeparador() {
    if (!filas.empty()) separadores.push_back(filas.size());
}

std::vector<size_t> Tabla::calcularAnchos() const {
    std::vector<size_t> anchos;
    for (size_t c = 0; c < columnas.size(); c++) {
        size_t mayor = Texto::ancho(columnas[c].titulo);
        for (const auto& fila : filas) {
            const size_t a = Texto::ancho(fila[c]);
            if (a > mayor) mayor = a;
        }
        anchos.push_back(mayor < columnas[c].anchoMaximo ? mayor : columnas[c].anchoMaximo);
    }
    // Una tabla vacia debe tener espacio para el texto "(sin datos)"
    const size_t MINIMO_VACIA = 14;
    size_t total = 0;
    for (size_t a : anchos) total += a + 3;
    if (filas.empty() && !anchos.empty() && total < MINIMO_VACIA) anchos.back() += MINIMO_VACIA - total;
    return anchos;
}

std::string Tabla::lineaHorizontal(const std::vector<size_t>& anchos, const char* izq,
                                   const char* medio, const char* der) const {
    std::string linea = izq;
    for (size_t c = 0; c < anchos.size(); c++) {
        linea += std::string(anchos[c] + 2, '-');
        linea += (c + 1 < anchos.size()) ? medio : der;
    }
    return linea;
}

void Tabla::imprimir(std::ostream& out) const {
    const std::vector<size_t> anchos = calcularAnchos();
    const std::string barra = "|";

    out << SANGRIA << lineaHorizontal(anchos, "+", "+", "+") << "\n" << SANGRIA << barra;
    for (size_t c = 0; c < columnas.size(); c++) {
        out << " " << Texto::ajustar(columnas[c].titulo, anchos[c], columnas[c].alineacion)
            << " " << barra;
    }
    out << "\n" << SANGRIA << lineaHorizontal(anchos, "+", "+", "+") << "\n";

    size_t siguienteSeparador = 0;
    for (size_t f = 0; f < filas.size(); f++) {
        while (siguienteSeparador < separadores.size() && separadores[siguienteSeparador] == f) {
            out << SANGRIA << lineaHorizontal(anchos, "+", "+", "+") << "\n";
            siguienteSeparador++;
        }
        out << SANGRIA << barra;
        for (size_t c = 0; c < columnas.size(); c++) {
            out << " " << Texto::ajustar(filas[f][c], anchos[c], columnas[c].alineacion) << " " << barra;
        }
        out << "\n";
    }
    if (filas.empty()) {
        size_t total = 0;
        for (size_t a : anchos) total += a + 3;
        out << SANGRIA << barra << Texto::ajustar(" (sin datos)", total - 1) << barra << "\n";
    }
    out << SANGRIA << lineaHorizontal(anchos, "+", filas.empty() ? "-" : "+", "+") << "\n";
}
