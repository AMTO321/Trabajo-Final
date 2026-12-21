#ifndef BUSQUEDABINARIA_H
#define BUSQUEDABINARIA_H

#include <vector>

// Busquedas sobre un arreglo (vector).
//
// La funcion 'comparar(elemento)' indica donde esta el elemento respecto a lo buscado:
//   < 0  el elemento va ANTES que lo buscado
//     0  es lo buscado
//   > 0  el elemento va DESPUES
//
// La busqueda binaria exige que el arreglo este ORDENADO con el mismo criterio. En cada paso
// mira el elemento del medio y descarta la mitad donde no puede estar: O(log n).
// Con 1000 elementos hace como maximo 10 comparaciones; la lineal puede necesitar 1000.
namespace Busqueda {

// Un paso de la busqueda binaria, para mostrarla paso a paso
struct Paso {
    int izquierda;
    int derecha;
    int medio;
    int comparacion;   // resultado de comparar(v[medio])
};

// Devuelve el indice de un elemento con comparar == 0, o -1.
template <typename T, typename Comparacion>
int binaria(const std::vector<T>& v, Comparacion comparar, std::vector<Paso>* pasos = nullptr) {
    if (pasos) pasos->clear();
    int izquierda = 0;
    int derecha = static_cast<int>(v.size()) - 1;
    while (izquierda <= derecha) {
        const int medio = izquierda + (derecha - izquierda) / 2;   // evita desbordar (izq + der)
        const int r = comparar(v[medio]);
        if (pasos) pasos->push_back({izquierda, derecha, medio, r});
        if (r == 0) return medio;
        if (r < 0) izquierda = medio + 1;    // lo buscado esta a la derecha
        else derecha = medio - 1;            // lo buscado esta a la izquierda
    }
    return -1;
}

// Primera posicion cuyo elemento NO va antes que lo buscado (comparar >= 0).
// Si todos van antes devuelve v.size(). Sirve para hallar el inicio de un grupo de
// elementos iguales, por ejemplo todos los apellidos que empiezan con "Al".
template <typename T, typename Comparacion>
int limiteInferior(const std::vector<T>& v, Comparacion comparar, std::vector<Paso>* pasos = nullptr) {
    if (pasos) pasos->clear();
    int izquierda = 0;
    int derecha = static_cast<int>(v.size());   // intervalo [izquierda, derecha)
    while (izquierda < derecha) {
        const int medio = izquierda + (derecha - izquierda) / 2;
        const int r = comparar(v[medio]);
        if (pasos) pasos->push_back({izquierda, derecha - 1, medio, r});
        if (r < 0) izquierda = medio + 1;
        else derecha = medio;
    }
    return izquierda;
}

// Busqueda lineal (secuencial), solo para comparar cuantas comparaciones hace.
template <typename T, typename Comparacion>
int lineal(const std::vector<T>& v, Comparacion comparar, int& comparaciones) {
    comparaciones = 0;
    for (size_t i = 0; i < v.size(); i++) {
        comparaciones++;
        if (comparar(v[i]) == 0) return static_cast<int>(i);
    }
    return -1;
}

}

#endif
