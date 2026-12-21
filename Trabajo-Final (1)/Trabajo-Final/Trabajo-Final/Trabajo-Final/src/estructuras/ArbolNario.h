#ifndef ARBOLNARIO_H
#define ARBOLNARIO_H

#include <string>
#include <vector>
#include <iostream>

// Nodo de un arbol n-ario: cada nodo puede tener cualquier cantidad de hijos.
class NodoArbol {
private:
    std::string texto;
    std::vector<NodoArbol*> hijos;

public:
    explicit NodoArbol(const std::string& texto) : texto(texto) {}
    ~NodoArbol() {
        for (NodoArbol* h : hijos) delete h;
    }
    NodoArbol(const NodoArbol&) = delete;
    NodoArbol& operator=(const NodoArbol&) = delete;

    const std::string& getTexto() const { return texto; }
    const std::vector<NodoArbol*>& getHijos() const { return hijos; }

    NodoArbol* agregarHijo(const std::string& textoHijo) {
        NodoArbol* nuevo = new NodoArbol(textoHijo);
        hijos.push_back(nuevo);
        return nuevo;
    }

    // Devuelve el hijo con ese texto; si no existe lo crea
    NodoArbol* hijoOCrear(const std::string& textoHijo) {
        for (NodoArbol* h : hijos) {
            if (h->texto == textoHijo) return h;
        }
        return agregarHijo(textoHijo);
    }
};

// Arbol n-ario que representa la jerarquia del proyecto:
//   Sistema -> Profesores -> profesor -> materia -> NRC
//           -> Horario semanal -> dia -> NRC
//           -> Catalogo de materias -> materia -> NRC
class ArbolNario {
private:
    NodoArbol* raiz;

    static void imprimirRec(const NodoArbol* nodo, const std::string& sangria, bool ultimo,
                            bool esRaiz, std::ostream& out);
    static bool contieneTexto(const std::string& texto, const std::string& buscado);
    static void buscarRec(NodoArbol* nodo, const std::string& buscado,
                          std::vector<std::string>& rutaActual,
                          std::vector<std::vector<std::string>>& resultados);
    static int alturaRec(const NodoArbol* nodo);
    static int contarRec(const NodoArbol* nodo, int& hojas);

public:
    explicit ArbolNario(const std::string& textoRaiz) : raiz(new NodoArbol(textoRaiz)) {}
    ~ArbolNario() { delete raiz; }
    ArbolNario(const ArbolNario&) = delete;
    ArbolNario& operator=(const ArbolNario&) = delete;

    NodoArbol* getRaiz() const { return raiz; }

    void imprimir(std::ostream& out) const;

    // Busqueda en profundidad: devuelve la ruta desde la raiz de cada nodo que contenga 'buscado'
    std::vector<std::vector<std::string>> buscar(const std::string& buscado) const;

    int altura() const;
    int totalNodos() const;
    int totalHojas() const;
};

#endif
