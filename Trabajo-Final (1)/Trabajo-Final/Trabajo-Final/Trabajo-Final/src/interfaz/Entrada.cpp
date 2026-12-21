#include "Entrada.h"
#include "Pantalla.h"
#include "Estilo.h"
#include "validacion.h"
#include "Texto.h"
#include <iostream>
#include <stdexcept>

namespace {
const size_t MAXIMO_DIGITOS = 9;   // asi std::stoi nunca se desborda

std::string indicador(const std::string& mensaje) { return mensaje; }
}

std::string Entrada::leerLinea(const std::string& mensaje) {
    std::cout << indicador(mensaje) << std::flush;
    std::string linea;
    if (!std::getline(std::cin, linea)) {
        throw std::runtime_error("entrada cerrada");
    }
    return Validacion::trim(linea);
}

int Entrada::leerEntero(const std::string& mensaje, int minimo, int maximo) {
    while (true) {
        const std::string texto = leerLinea(mensaje);
        if (!Validacion::soloNumeros(texto) || texto.size() > MAXIMO_DIGITOS) {
            Pantalla::error("Ingrese un número entero entre " + std::to_string(minimo) + " y " +
                            std::to_string(maximo) + ".");
            continue;
        }
        const int valor = std::stoi(texto);
        if (valor < minimo || valor > maximo) {
            Pantalla::error("El valor debe estar entre " + std::to_string(minimo) + " y " +
                            std::to_string(maximo) + ".");
            continue;
        }
        return valor;
    }
}

bool Entrada::confirmar(const std::string& mensaje) {
    while (true) {
        const std::string r = Validacion::aMayusculas(leerLinea(mensaje + " (s/n): "));
        if (r == "S" || r == "SI") return true;
        if (r == "N" || r == "NO") return false;
        Pantalla::error("Responda 's' o 'n'.");
    }
}

bool Entrada::pedirTexto(const std::string& mensaje, std::string& destino, Revisor revisar) {
    while (true) {
        const std::string texto = leerLinea(mensaje);
        if (texto == "0") return false;
        const std::string problema = revisar(texto);
        if (problema.empty()) {
            destino = texto;
            return true;
        }
        Pantalla::error(problema);
    }
}

void Entrada::mostrarOpciones(const std::string& titulo, const std::vector<std::string>& opciones) {
    const size_t MAXIMO_EN_UNA_COLUMNA = 9;
    const size_t COLUMNAS = opciones.size() > 18 ? 3 : 2;
    const size_t anchoNumero = std::to_string(opciones.size()).size();
    auto clave = [anchoNumero](size_t n) {
        return Texto::ajustar(std::to_string(n), anchoNumero, Alineacion::DERECHA) + ". ";
    };

    std::cout << "\n" << titulo << ":\n";
    if (opciones.size() <= MAXIMO_EN_UNA_COLUMNA) {
        for (size_t i = 0; i < opciones.size(); i++) std::cout << "  " << clave(i + 1) << opciones[i] << "\n";
    } else {
        // Se llena por columnas: 1-5 en la primera, 6-10 en la segunda...
        const size_t filas = (opciones.size() + COLUMNAS - 1) / COLUMNAS;
        const size_t anchoCelda = (Pantalla::ANCHO - 4) / COLUMNAS - anchoNumero - 3;
        for (size_t f = 0; f < filas; f++) {
            std::cout << "  ";
            for (size_t c = 0; c < COLUMNAS; c++) {
                const size_t i = c * filas + f;
                if (i >= opciones.size()) break;
                std::cout << clave(i + 1) << Texto::ajustar(opciones[i], anchoCelda);
            }
            std::cout << "\n";
        }
    }
    std::cout << "  " << clave(0) << "Cancelar\n";
}

int Entrada::elegir(const std::string& pregunta, const std::vector<std::string>& opciones) {
    mostrarOpciones(pregunta, opciones);
    return leerEntero("Opción: ", 0, static_cast<int>(opciones.size()));
}
