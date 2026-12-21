#ifndef ORDENAMIENTO_H
#define ORDENAMIENTO_H

#include <vector>
#include <utility>
#include <cstddef>
#include <functional>

// QuickSort generico con estadisticas y observador.
//
// Idea: se elige un PIVOTE, se reacomoda el arreglo para que todo lo menor quede a su
// izquierda y lo demas a su derecha (PARTICION) y se repite con cada lado.
//   - Pivote por mediana de tres (inicio, medio, fin): evita el peor caso O(n^2) cuando
//     el arreglo ya viene ordenado o invertido.
//   - Particion de Lomuto.
//   - Se recurre sobre la parte mas pequena y se itera sobre la grande: la pila de
//     llamadas nunca pasa de O(log n).
// Promedio O(n log n). En el lugar (no usa arreglos extra).
namespace Ordenamiento {

// Contadores que se llenan mientras se ordena
struct Estadisticas {
    size_t comparaciones = 0;
    size_t intercambios = 0;
    size_t particiones = 0;
    int profundidadMaxima = 0;
};

template <typename T>
class QuickSort {
public:
    using Comparador = std::function<bool(const T&, const T&)>;
    // Se llama despues de cada particion: arreglo, inicio, fin y posicion final del pivote
    using Observador = std::function<void(const std::vector<T>&, int, int, int)>;

private:
    Comparador menorQue;
    Observador observador;
    Estadisticas stats;

    bool menor(const T& a, const T& b) {
        stats.comparaciones++;
        return menorQue(a, b);
    }

    void intercambiar(std::vector<T>& v, int i, int j) {
        if (i == j) return;
        std::swap(v[i], v[j]);
        stats.intercambios++;
    }

    // Deja la mediana de (inicio, medio, fin) en la posicion 'fin' para usarla como pivote
    void medianaDeTres(std::vector<T>& v, int inicio, int fin) {
        const int medio = inicio + (fin - inicio) / 2;
        if (menor(v[medio], v[inicio])) intercambiar(v, medio, inicio);
        if (menor(v[fin], v[inicio]))   intercambiar(v, fin, inicio);
        if (menor(v[medio], v[fin]))    intercambiar(v, medio, fin);
    }

    // Particion de Lomuto: el pivote termina en su posicion definitiva, que se devuelve
    int particion(std::vector<T>& v, int inicio, int fin) {
        medianaDeTres(v, inicio, fin);
        const T pivote = v[fin];
        int i = inicio - 1;
        for (int j = inicio; j < fin; j++) {
            if (menor(v[j], pivote)) {
                i++;
                intercambiar(v, i, j);
            }
        }
        intercambiar(v, i + 1, fin);
        stats.particiones++;
        if (observador) observador(v, inicio, fin, i + 1);
        return i + 1;
    }

    void ordenarRango(std::vector<T>& v, int inicio, int fin, int profundidad) {
        if (profundidad > stats.profundidadMaxima) stats.profundidadMaxima = profundidad;
        while (inicio < fin) {
            const int p = particion(v, inicio, fin);
            if (p - inicio < fin - p) {
                ordenarRango(v, inicio, p - 1, profundidad + 1);
                inicio = p + 1;
            } else {
                ordenarRango(v, p + 1, fin, profundidad + 1);
                fin = p - 1;
            }
        }
    }

public:
    explicit QuickSort(Comparador menorQue) : menorQue(menorQue) {}

    void observar(Observador o) { observador = o; }

    void ordenar(std::vector<T>& v) {
        stats = Estadisticas();
        if (v.size() > 1) ordenarRango(v, 0, static_cast<int>(v.size()) - 1, 1);
    }

    const Estadisticas& estadisticas() const { return stats; }
};

// Atajo: ordena con QuickSort y devuelve las estadisticas
template <typename T, typename Comparador>
Estadisticas quickSort(std::vector<T>& v, Comparador menorQue) {
    QuickSort<T> qs(menorQue);
    qs.ordenar(v);
    return qs.estadisticas();
}

// QuickSort no es ESTABLE: dos elementos "iguales" pueden cambiar de orden.
// Para hacerlo estable se ordena cada elemento junto a su posicion original y,
// cuando dos elementos empatan, gana el que estaba antes.
template <typename T, typename Comparador>
Estadisticas quickSortEstable(std::vector<T>& v, Comparador menorQue) {
    std::vector<std::pair<T, size_t>> pares;
    pares.reserve(v.size());
    for (size_t i = 0; i < v.size(); i++) pares.push_back({v[i], i});

    Estadisticas stats = quickSort(pares, [&menorQue](const std::pair<T, size_t>& a,
                                                      const std::pair<T, size_t>& b) {
        if (menorQue(a.first, b.first)) return true;
        if (menorQue(b.first, a.first)) return false;
        return a.second < b.second;
    });
    for (size_t i = 0; i < v.size(); i++) v[i] = pares[i].first;
    return stats;
}

}

#endif
