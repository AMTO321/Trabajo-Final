#include "Texto.h"
#include <sstream>
#include <iomanip>

namespace {
// Un byte de continuacion UTF-8 tiene la forma 10xxxxxx
bool esContinuacion(unsigned char c) { return (c & 0xC0) == 0x80; }

// Largo en bytes de la secuencia de escape ANSI que empieza en i (0 si no hay)
size_t largoEscape(const std::string& t, size_t i) {
    if (t[i] != '\033' || i + 1 >= t.size() || t[i + 1] != '[') return 0;
    size_t j = i + 2;
    while (j < t.size() && t[j] != 'm') j++;
    return j < t.size() ? j - i + 1 : 0;
}
}

size_t Texto::ancho(const std::string& texto) {
    size_t columnas = 0;
    for (size_t i = 0; i < texto.size(); i++) {
        const size_t esc = largoEscape(texto, i);
        if (esc) { i += esc - 1; continue; }
        if (!esContinuacion(static_cast<unsigned char>(texto[i]))) columnas++;
    }
    return columnas;
}

std::string Texto::sinColores(const std::string& texto) {
    std::string limpio;
    for (size_t i = 0; i < texto.size(); i++) {
        const size_t esc = largoEscape(texto, i);
        if (esc) { i += esc - 1; continue; }
        limpio += texto[i];
    }
    return limpio;
}

std::string Texto::recortar(const std::string& texto, size_t columnas) {
    if (ancho(texto) <= columnas) return texto;
    if (columnas == 0) return "";
    const std::string limpio = sinColores(texto);
    std::string resultado;
    size_t usadas = 0;
    for (size_t i = 0; i < limpio.size(); i++) {
        const unsigned char c = static_cast<unsigned char>(limpio[i]);
        if (!esContinuacion(c)) {
            if (usadas == columnas - 1) break;
            usadas++;
        }
        resultado += limpio[i];
    }
    return resultado + "…";
}

std::string Texto::ajustar(const std::string& texto, size_t columnas, Alineacion alineacion) {
    const std::string corto = recortar(texto, columnas);
    const size_t falta = columnas - ancho(corto);
    switch (alineacion) {
        case Alineacion::DERECHA: return std::string(falta, ' ') + corto;
        case Alineacion::CENTRO:  return std::string(falta / 2, ' ') + corto + std::string(falta - falta / 2, ' ');
        case Alineacion::IZQUIERDA: break;
    }
    return corto + std::string(falta, ' ');
}

std::string Texto::repetir(const std::string& pieza, size_t veces) {
    std::string r;
    for (size_t i = 0; i < veces; i++) r += pieza;
    return r;
}

std::string Texto::titulo(const std::string& texto) {
    const size_t inicio = texto.find_first_not_of(' ');
    if (inicio == std::string::npos) return "";
    std::string r = texto.substr(inicio, texto.find_last_not_of(' ') - inicio + 1);
    for (size_t i = 0; i < r.size(); i++) {
        const unsigned char c = static_cast<unsigned char>(r[i]);
        if (c >= 'a' && c <= 'z') {
            r[i] = static_cast<char>(c - 32);
        } else if (c == 0xC3 && i + 1 < r.size()) {
            // En UTF-8, á é í ó ú ñ ü son 0xC3 0xA0..0xBE; su mayuscula esta 0x20 antes
            const unsigned char d = static_cast<unsigned char>(r[i + 1]);
            if (d >= 0xA0 && d <= 0xBE && d != 0xB7) r[i + 1] = static_cast<char>(d - 0x20);
            i++;
        }
    }
    return r;
}

std::vector<std::string> Texto::envolver(const std::string& texto, size_t columnas) {
    std::vector<std::string> lineas;
    std::istringstream palabras(texto);
    std::string palabra, actual;
    while (palabras >> palabra) {
        if (!actual.empty() && ancho(actual) + 1 + ancho(palabra) > columnas) {
            lineas.push_back(actual);
            actual.clear();
        }
        actual += (actual.empty() ? "" : " ") + palabra;
    }
    if (!actual.empty()) lineas.push_back(actual);
    return lineas;
}

namespace {
std::string agruparMiles(const std::string& digitos) {
    std::string r;
    int cuenta = 0;
    for (size_t i = digitos.size(); i > 0; i--) {
        r.insert(r.begin(), digitos[i - 1]);
        if (++cuenta % 3 == 0 && i > 1) r.insert(r.begin(), '.');
    }
    return r;
}
}

std::string Texto::numeroConMiles(long long n) {
    if (n < 0) return "-" + agruparMiles(std::to_string(-static_cast<unsigned long long>(n)));
    return agruparMiles(std::to_string(n));
}

std::string Texto::numeroGrande(unsigned long long n) {
    return agruparMiles(std::to_string(n));
}

std::string Texto::decimal(double valor, int decimales) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(decimales) << valor;
    return out.str();
}
