#include "Estilo.h"

namespace {
const char* REINICIAR = "\033[0m";
const char* NEGRITA = "\033[1m";
const char* CURSIVA = "\033[3m";

// 38 = color de letra, 48 = color de fondo
std::string rgb(int r, int g, int b, bool deFondo) {
    return std::string(deFondo ? "\033[48;2;" : "\033[38;2;") + std::to_string(r) + ";" +
           std::to_string(g) + ";" + std::to_string(b) + "m";
}
}

bool Estilo::colores = false;

void Estilo::activarColores(bool activar) { colores = activar; }
bool Estilo::coloresActivos() { return colores; }

std::string Estilo::codigo(Tono tono, bool f) {
    switch (tono) {
        case Tono::TEXTO:    return rgb(235, 219, 178, f);
        case Tono::TENUE:    return rgb(168, 153, 132, f);
        case Tono::BORDE:    return rgb(102, 92, 84, f);
        case Tono::OSCURO:   return rgb(29, 32, 33, f);
        case Tono::BARRA:    return rgb(60, 56, 54, f);
        case Tono::NARANJA:  return rgb(254, 128, 25, f);
        case Tono::AZUL:     return rgb(131, 165, 152, f);
        case Tono::ACUA:     return rgb(142, 192, 124, f);
        case Tono::TURQUESA: return rgb(104, 157, 106, f);
        case Tono::VERDE:    return rgb(184, 187, 38, f);
        case Tono::AMARILLO: return rgb(250, 189, 47, f);
        case Tono::DURAZNO:  return rgb(214, 93, 14, f);
        case Tono::ROJO:     return rgb(251, 73, 52, f);
        case Tono::ROSA:     return rgb(211, 134, 155, f);
    }
    return "";
}

std::string Estilo::pintar(const std::string& texto, Tono tono) {
    if (!colores || texto.empty()) return texto;
    return codigo(tono) + texto + REINICIAR;
}

std::string Estilo::negrita(const std::string& texto, Tono tono) {
    if (!colores || texto.empty()) return texto;
    return std::string(NEGRITA) + codigo(tono) + texto + REINICIAR;
}

std::string Estilo::tenue(const std::string& texto) {
    return pintar(texto, Tono::TENUE);
}

std::string Estilo::cursiva(const std::string& texto, Tono tono) {
    if (!colores || texto.empty()) return texto;
    return std::string(CURSIVA) + codigo(tono) + texto + REINICIAR;
}

std::string Estilo::etiqueta(const std::string& texto, Tono fondo, Tono letra, bool enNegrita) {
    if (!colores || texto.empty()) return texto;
    return (enNegrita ? std::string(NEGRITA) : std::string()) + codigo(fondo, true) + codigo(letra) + texto + REINICIAR;
}
