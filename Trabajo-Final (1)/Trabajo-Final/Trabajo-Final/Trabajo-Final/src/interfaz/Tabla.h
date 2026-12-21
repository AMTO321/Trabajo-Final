#ifndef TABLA_H
#define TABLA_H

#include <string>
#include <vector>
#include <iostream>
#include "Texto.h"

// Tabla con bordes redondeados. Calcula sola el ancho de cada columna.
//
//   Tabla t({"NRC", "Materia", "Docente"});
//   t.alinear(0, Alineacion::DERECHA);
//   t.agregarFila({"10001", "Algebra Lineal", "Toa Adrian"});
//   t.imprimir();
class Tabla {
private:
    struct Columna {
        std::string titulo;
        Alineacion alineacion;
        size_t anchoMaximo;
    };

    std::vector<Columna> columnas;
    std::vector<std::vector<std::string>> filas;
    std::vector<size_t> separadores;   // indices de fila antes de los cuales va una linea

    std::vector<size_t> calcularAnchos() const;
    std::string lineaHorizontal(const std::vector<size_t>& anchos, const char* izq,
                                const char* medio, const char* der) const;

public:
    explicit Tabla(const std::vector<std::string>& titulos);

    Tabla& alinear(size_t columna, Alineacion alineacion);
    Tabla& limitar(size_t columna, size_t anchoMaximo);

    void agregarFila(const std::vector<std::string>& celdas);
    void agregarSeparador();
    size_t totalFilas() const { return filas.size(); }

    void imprimir(std::ostream& out = std::cout) const;
};

#endif
