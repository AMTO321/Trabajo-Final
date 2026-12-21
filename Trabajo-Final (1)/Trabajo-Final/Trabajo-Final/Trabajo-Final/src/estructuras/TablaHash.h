#ifndef TABLAHASH_H
#define TABLAHASH_H

#include <string>
#include <vector>
#include <cstddef>

// Tabla hash con ENCADENAMIENTO SEPARADO.
//
// La clave (cedula, NRC, codigo...) pasa por la funcion hash djb2, que la convierte en un
// numero grande; el residuo de dividirlo para la capacidad indica la CUBETA donde se guarda.
// Si dos claves caen en la misma cubeta (COLISION) se encadenan en una lista enlazada.
//
//   insertar / buscar / eliminar: O(1) en promedio
//
// Cuando el FACTOR DE CARGA (elementos / cubetas) pasa de 0.75 la tabla crece al doble + 1
// y reubica todas las claves (REHASH), para que las cadenas sigan siendo cortas.
template <typename V>
class TablaHash {
private:
    struct Celda {
        std::string clave;
        V valor;
        Celda* siguiente;
        Celda(const std::string& c, const V& v, Celda* s) : clave(c), valor(v), siguiente(s) {}
    };

    static constexpr double CARGA_MAXIMA = 0.75;

    Celda** cubetas;
    size_t capacidad;
    size_t cantidad;
    size_t rehashes;

    size_t posicion(const std::string& clave, size_t cap) const { return valorHash(clave) % cap; }

    Celda* buscarCelda(const std::string& clave, size_t* comparaciones) const {
        if (comparaciones) *comparaciones = 0;
        for (Celda* c = cubetas[posicion(clave, capacidad)]; c; c = c->siguiente) {
            if (comparaciones) (*comparaciones)++;
            if (c->clave == clave) return c;
        }
        return nullptr;
    }

    void rehash() {
        const size_t nuevaCap = capacidad * 2 + 1;
        Celda** nuevas = new Celda*[nuevaCap]();
        for (size_t i = 0; i < capacidad; i++) {
            Celda* actual = cubetas[i];
            while (actual) {
                Celda* sig = actual->siguiente;
                const size_t pos = posicion(actual->clave, nuevaCap);
                actual->siguiente = nuevas[pos];
                nuevas[pos] = actual;
                actual = sig;
            }
        }
        delete[] cubetas;
        cubetas = nuevas;
        capacidad = nuevaCap;
        rehashes++;
    }

public:
    explicit TablaHash(size_t capacidadInicial = 13)
        : cubetas(nullptr), capacidad(capacidadInicial < 3 ? 3 : capacidadInicial), cantidad(0), rehashes(0) {
        cubetas = new Celda*[capacidad]();
    }

    // La tabla maneja memoria dinamica: no se permite copiarla
    TablaHash(const TablaHash&) = delete;
    TablaHash& operator=(const TablaHash&) = delete;

    ~TablaHash() {
        vaciar();
        delete[] cubetas;
    }

    // Funcion hash djb2 (Dan Bernstein): h = h * 33 + caracter, empezando en 5381
    static size_t valorHash(const std::string& clave) {
        size_t h = 5381;
        for (unsigned char c : clave) h = ((h << 5) + h) + c;
        return h;
    }

    // Inserta la clave o, si ya existe, actualiza su valor
    void insertar(const std::string& clave, const V& valor) {
        Celda* existente = buscarCelda(clave, nullptr);
        if (existente) {
            existente->valor = valor;
            return;
        }
        const size_t pos = posicion(clave, capacidad);
        cubetas[pos] = new Celda(clave, valor, cubetas[pos]);
        cantidad++;
        if (factorCarga() > CARGA_MAXIMA) rehash();
    }

    // Puntero al valor o nullptr si la clave no existe
    V* buscar(const std::string& clave) {
        Celda* c = buscarCelda(clave, nullptr);
        return c ? &c->valor : nullptr;
    }

    const V* buscar(const std::string& clave) const {
        const Celda* c = buscarCelda(clave, nullptr);
        return c ? &c->valor : nullptr;
    }

    // Igual que buscar, pero cuenta cuantas claves de la cadena se compararon
    const V* buscar(const std::string& clave, size_t& comparaciones) const {
        const Celda* c = buscarCelda(clave, &comparaciones);
        return c ? &c->valor : nullptr;
    }

    bool contiene(const std::string& clave) const { return buscar(clave) != nullptr; }

    bool eliminar(const std::string& clave) {
        const size_t pos = posicion(clave, capacidad);
        Celda* anterior = nullptr;
        for (Celda* c = cubetas[pos]; c; anterior = c, c = c->siguiente) {
            if (c->clave == clave) {
                if (anterior) anterior->siguiente = c->siguiente;
                else cubetas[pos] = c->siguiente;
                delete c;
                cantidad--;
                return true;
            }
        }
        return false;
    }

    void vaciar() {
        for (size_t i = 0; i < capacidad; i++) {
            Celda* actual = cubetas[i];
            while (actual) {
                Celda* sig = actual->siguiente;
                delete actual;
                actual = sig;
            }
            cubetas[i] = nullptr;
        }
        cantidad = 0;
    }

    // ---------------------------------------------------------- consultas para mostrar la tabla
    size_t posicionDe(const std::string& clave) const { return posicion(clave, capacidad); }
    size_t getCantidad() const { return cantidad; }
    size_t getCapacidad() const { return capacidad; }
    size_t getRehashes() const { return rehashes; }
    double factorCarga() const { return static_cast<double>(cantidad) / capacidad; }

    // Claves guardadas en una cubeta, en el orden de su cadena
    std::vector<std::string> clavesEnCubeta(size_t cubeta) const {
        std::vector<std::string> claves;
        if (cubeta >= capacidad) return claves;
        for (Celda* c = cubetas[cubeta]; c; c = c->siguiente) claves.push_back(c->clave);
        return claves;
    }

    size_t cubetasOcupadas() const {
        size_t ocupadas = 0;
        for (size_t i = 0; i < capacidad; i++) if (cubetas[i]) ocupadas++;
        return ocupadas;
    }

    // Una colision por cada clave extra que comparte cubeta
    size_t colisiones() const { return cantidad - cubetasOcupadas(); }

    size_t cadenaMasLarga() const {
        size_t mayor = 0;
        for (size_t i = 0; i < capacidad; i++) {
            size_t largo = 0;
            for (Celda* c = cubetas[i]; c; c = c->siguiente) largo++;
            if (largo > mayor) mayor = largo;
        }
        return mayor;
    }
};

#endif
