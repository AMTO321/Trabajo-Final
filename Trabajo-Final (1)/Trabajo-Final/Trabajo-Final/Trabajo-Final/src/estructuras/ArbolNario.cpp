#include "ArbolNario.h"
#include <cctype>

void ArbolNario::imprimirRec(const NodoArbol* nodo, const std::string& sangria, bool ultimo,
                             bool esRaiz, std::ostream& out) {
    if (esRaiz) {
        out << nodo->getTexto() << "\n";
    } else {
        out << sangria << (ultimo ? "└── " : "├── ") << nodo->getTexto() << "\n";
    }
    const std::vector<NodoArbol*>& hijos = nodo->getHijos();
    std::string nuevaSangria = esRaiz ? "" : sangria + (ultimo ? "    " : "│   ");
    for (size_t i = 0; i < hijos.size(); i++) {
        imprimirRec(hijos[i], nuevaSangria, i + 1 == hijos.size(), false, out);
    }
}

void ArbolNario::imprimir(std::ostream& out) const {
    imprimirRec(raiz, "", true, true, out);
}

bool ArbolNario::contieneTexto(const std::string& texto, const std::string& buscado) {
    if (buscado.empty() || buscado.size() > texto.size()) return false;
    for (size_t i = 0; i + buscado.size() <= texto.size(); i++) {
        size_t k = 0;
        while (k < buscado.size() &&
               std::toupper(static_cast<unsigned char>(texto[i + k])) ==
               std::toupper(static_cast<unsigned char>(buscado[k]))) {
            k++;
        }
        if (k == buscado.size()) return true;
    }
    return false;
}

void ArbolNario::buscarRec(NodoArbol* nodo, const std::string& buscado,
                           std::vector<std::string>& rutaActual,
                           std::vector<std::vector<std::string>>& resultados) {
    rutaActual.push_back(nodo->getTexto());
    if (contieneTexto(nodo->getTexto(), buscado)) resultados.push_back(rutaActual);
    for (NodoArbol* h : nodo->getHijos()) buscarRec(h, buscado, rutaActual, resultados);
    rutaActual.pop_back();
}

std::vector<std::vector<std::string>> ArbolNario::buscar(const std::string& buscado) const {
    std::vector<std::vector<std::string>> resultados;
    std::vector<std::string> ruta;
    buscarRec(raiz, buscado, ruta, resultados);
    return resultados;
}

int ArbolNario::alturaRec(const NodoArbol* nodo) {
    int mayor = 0;
    for (const NodoArbol* h : nodo->getHijos()) {
        int a = alturaRec(h);
        if (a > mayor) mayor = a;
    }
    return mayor + 1;
}

int ArbolNario::contarRec(const NodoArbol* nodo, int& hojas) {
    if (nodo->getHijos().empty()) hojas++;
    int total = 1;
    for (const NodoArbol* h : nodo->getHijos()) total += contarRec(h, hojas);
    return total;
}

int ArbolNario::altura() const { return alturaRec(raiz); }

int ArbolNario::totalNodos() const {
    int hojas = 0;
    return contarRec(raiz, hojas);
}

int ArbolNario::totalHojas() const {
    int hojas = 0;
    contarRec(raiz, hojas);
    return hojas;
}
