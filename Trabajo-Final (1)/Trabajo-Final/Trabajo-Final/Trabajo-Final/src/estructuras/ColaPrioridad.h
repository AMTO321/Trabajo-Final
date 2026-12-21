#ifndef COLAPRIORIDAD_H
#define COLAPRIORIDAD_H

#include <vector>
#include <cstddef>
#include <stdexcept>
#include <utility>

// Cola de prioridad de MINIMOS implementada con un monticulo binario (min-heap).
//
// El monticulo se guarda en un arreglo: el elemento i tiene a sus hijos en 2i+1 y 2i+2
// y a su padre en (i-1)/2. La regla del monticulo es que cada padre tiene una prioridad
// menor o igual que la de sus hijos, asi el minimo siempre esta en la posicion 0.
//
//   insertar      O(log n)  se agrega al final y "sube" mientras sea menor que su padre
//   extraerMinimo O(log n)  el ultimo pasa a la raiz y "baja" hacia el hijo menor
//   verMinimo     O(1)
//
// La usa Dijkstra para elegir en cada paso el vertice con la menor distancia conocida.
template <typename T>
class ColaPrioridad {
private:
    struct Elemento {
        T valor;
        long long prioridad;
    };

    std::vector<Elemento> monticulo;

    static size_t padre(size_t i) { return (i - 1) / 2; }
    static size_t hijoIzquierdo(size_t i) { return 2 * i + 1; }
    static size_t hijoDerecho(size_t i) { return 2 * i + 2; }

    void subir(size_t i) {
        while (i > 0 && monticulo[i].prioridad < monticulo[padre(i)].prioridad) {
            std::swap(monticulo[i], monticulo[padre(i)]);
            i = padre(i);
        }
    }

    void bajar(size_t i) {
        const size_t n = monticulo.size();
        while (true) {
            size_t menor = i;
            const size_t izq = hijoIzquierdo(i);
            const size_t der = hijoDerecho(i);
            if (izq < n && monticulo[izq].prioridad < monticulo[menor].prioridad) menor = izq;
            if (der < n && monticulo[der].prioridad < monticulo[menor].prioridad) menor = der;
            if (menor == i) return;
            std::swap(monticulo[i], monticulo[menor]);
            i = menor;
        }
    }

public:
    void insertar(const T& valor, long long prioridad) {
        monticulo.push_back({valor, prioridad});
        subir(monticulo.size() - 1);
    }

    // Quita y devuelve el elemento de menor prioridad. Si se pasa 'prioridad', deja ahi su valor.
    T extraerMinimo(long long* prioridad = nullptr) {
        if (monticulo.empty()) throw std::out_of_range("cola de prioridad vacia");
        Elemento raiz = monticulo.front();
        monticulo.front() = monticulo.back();
        monticulo.pop_back();
        if (!monticulo.empty()) bajar(0);
        if (prioridad) *prioridad = raiz.prioridad;
        return raiz.valor;
    }

    const T& verMinimo() const {
        if (monticulo.empty()) throw std::out_of_range("cola de prioridad vacia");
        return monticulo.front().valor;
    }

    bool estaVacia() const { return monticulo.empty(); }
    size_t tamanio() const { return monticulo.size(); }
};

#endif
