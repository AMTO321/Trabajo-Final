#include "mini_test.h"
#include "ColaPrioridad.h"
#include "Grafo.h"
#include "Ordenamiento.h"
#include "BusquedaBinaria.h"
#include "TablaHash.h"
#include <string>
#include <vector>
#include <algorithm>

// =====================================================================
//  ColaPrioridad (monticulo binario)
// =====================================================================
TEST(ColaPrioridad_extraeEnOrden) {
    ColaPrioridad<std::string> cola;
    CHECK(cola.estaVacia());
    cola.insertar("c", 30);
    cola.insertar("a", 10);
    cola.insertar("e", 50);
    cola.insertar("b", 20);
    cola.insertar("d", 40);
    CHECK_EQ(cola.tamanio(), 5u);
    CHECK_EQ(cola.verMinimo(), std::string("a"));
    long long p = 0;
    CHECK_EQ(cola.extraerMinimo(&p), std::string("a"));
    CHECK_EQ(p, 10LL);
    CHECK_EQ(cola.extraerMinimo(), std::string("b"));
    CHECK_EQ(cola.extraerMinimo(), std::string("c"));
    CHECK_EQ(cola.extraerMinimo(), std::string("d"));
    CHECK_EQ(cola.extraerMinimo(), std::string("e"));
    CHECK(cola.estaVacia());
    CHECK_THROWS(cola.extraerMinimo());
    CHECK_THROWS(cola.verMinimo());
}

TEST(ColaPrioridad_muchosElementos) {
    ColaPrioridad<int> cola;
    std::vector<int> valores = {42, 7, 19, 3, 88, 3, 51, 0, 64, 12, 7, 99, 25};
    for (int v : valores) cola.insertar(v, v);
    std::sort(valores.begin(), valores.end());
    for (int esperado : valores) CHECK_EQ(cola.extraerMinimo(), esperado);
}

// =====================================================================
//  Grafo ponderado
// =====================================================================
TEST(Grafo_aristas) {
    Grafo g;
    CHECK(g.agregarArista("A", "B", 5));
    CHECK_FALSE(g.agregarArista("A", "B", 9));    // repetida
    CHECK_FALSE(g.agregarArista("B", "A", 9));    // no dirigido: es la misma
    CHECK_FALSE(g.agregarArista("A", "A", 1));    // lazo
    CHECK_FALSE(g.agregarArista("A", "C", 0));    // peso no positivo
    CHECK_FALSE(g.agregarArista("A", "C", -4));
    CHECK_EQ(g.totalVertices(), 2u);               // C no se creo
    CHECK_EQ(g.totalAristas(), 1u);
    int a = g.indiceDe("A"), b = g.indiceDe("B");
    CHECK_EQ(g.pesoArista(a, b), 5);
    CHECK_EQ(g.pesoArista(b, a), 5);
    CHECK_EQ(g.indiceDe("Z"), -1);
    CHECK_EQ(g.pesoArista(a, 99), -1);
    CHECK(g.eliminarArista("B", "A"));
    CHECK_FALSE(g.existeArista(a, b));
    CHECK_FALSE(g.eliminarArista("A", "B"));
    CHECK_FALSE(g.eliminarArista("A", "Z"));
}

TEST(Grafo_dirigido) {
    Grafo g(true);
    CHECK(g.agregarArista("A", "B", 2));
    CHECK(g.agregarArista("B", "A", 7));          // en dirigido es otra arista
    CHECK_EQ(g.totalAristas(), 2u);
    CHECK_EQ(g.pesoArista(g.indiceDe("A"), g.indiceDe("B")), 2);
    CHECK_EQ(g.pesoArista(g.indiceDe("B"), g.indiceDe("A")), 7);
}

// Grafo clasico de ejemplo:
//   A-B 4, A-C 2, B-C 1, B-D 5, C-D 8, C-E 10, D-E 2, D-F 6, E-F 2
// Desde A: A=0, C=2, B=3, D=8, E=10, F=12
TEST(Grafo_dijkstraDistancias) {
    Grafo g;
    g.agregarArista("A", "B", 4);
    g.agregarArista("A", "C", 2);
    g.agregarArista("B", "C", 1);
    g.agregarArista("B", "D", 5);
    g.agregarArista("C", "D", 8);
    g.agregarArista("C", "E", 10);
    g.agregarArista("D", "E", 2);
    g.agregarArista("D", "F", 6);
    g.agregarArista("E", "F", 2);
    g.agregarVertice("AISLADO");

    ResultadoDijkstra r = g.dijkstra(g.indiceDe("A"));
    CHECK_EQ(r.distancia[g.indiceDe("A")], 0LL);
    CHECK_EQ(r.distancia[g.indiceDe("C")], 2LL);
    CHECK_EQ(r.distancia[g.indiceDe("B")], 3LL);   // A-C-B mejor que A-B
    CHECK_EQ(r.distancia[g.indiceDe("D")], 8LL);
    CHECK_EQ(r.distancia[g.indiceDe("E")], 10LL);
    CHECK_EQ(r.distancia[g.indiceDe("F")], 12LL);
    CHECK_FALSE(r.alcanzable(g.indiceDe("AISLADO")));
    CHECK(r.caminoHacia(g.indiceDe("AISLADO")).empty());

    std::vector<int> camino = r.caminoHacia(g.indiceDe("F"));
    std::vector<std::string> nombres;
    for (int v : camino) nombres.push_back(g.etiqueta(v));
    CHECK(nombres == std::vector<std::string>({"A", "C", "B", "D", "E", "F"}));

    std::vector<int> aSiMismo = r.caminoHacia(g.indiceDe("A"));
    CHECK_EQ(aSiMismo.size(), 1u);
    CHECK(r.traza.empty());                          // sin traza si no se pide
}

TEST(Grafo_dijkstraTraza) {
    Grafo g;
    g.agregarArista("A", "B", 4);
    g.agregarArista("A", "C", 1);
    g.agregarArista("C", "B", 1);
    ResultadoDijkstra r = g.dijkstra(g.indiceDe("A"), true);
    CHECK_EQ(r.traza.size(), 3u);                    // un paso por vertice alcanzable
    CHECK_EQ(g.etiqueta(r.traza[0].vertice), std::string("A"));
    CHECK_EQ(g.etiqueta(r.traza[1].vertice), std::string("C"));
    CHECK_EQ(g.etiqueta(r.traza[2].vertice), std::string("B"));
    // Desde C se mejora B de 4 a 2
    bool mejoroB = false;
    for (const Relajacion& rel : r.traza[1].relajaciones) {
        if (g.etiqueta(rel.vecino) == "B") {
            CHECK_EQ(rel.distanciaAnterior, 4LL);
            CHECK_EQ(rel.distanciaPropuesta, 2LL);
            mejoroB = rel.mejora;
        }
    }
    CHECK(mejoroB);
}

TEST(Grafo_dijkstraOrigenInvalido) {
    Grafo g;
    g.agregarArista("A", "B", 1);
    ResultadoDijkstra r = g.dijkstra(-1);
    CHECK_FALSE(r.alcanzable(0));
    CHECK_FALSE(r.alcanzable(1));
}

// =====================================================================
//  QuickSort
// =====================================================================
TEST(QuickSort_ordenaYCuenta) {
    std::vector<int> v = {9, 3, 7, 1, 8, 2, 6, 5, 4, 0};
    Ordenamiento::Estadisticas e = Ordenamiento::quickSort(v, [](int a, int b) { return a < b; });
    CHECK(v == std::vector<int>({0, 1, 2, 3, 4, 5, 6, 7, 8, 9}));
    CHECK(e.comparaciones > 0);
    CHECK(e.particiones > 0);
    CHECK(e.profundidadMaxima >= 1);

    std::vector<int> desc = {1, 5, 3};
    Ordenamiento::quickSort(desc, [](int a, int b) { return a > b; });
    CHECK(desc == std::vector<int>({5, 3, 1}));

    std::vector<int> vacio;
    Ordenamiento::Estadisticas ev = Ordenamiento::quickSort(vacio, [](int a, int b) { return a < b; });
    CHECK_EQ(ev.comparaciones, 0u);
}

TEST(QuickSort_peorCasoControlado) {
    // Ya ordenado: con mediana de tres la profundidad se mantiene baja
    std::vector<int> v;
    for (int i = 0; i < 1000; i++) v.push_back(i);
    Ordenamiento::Estadisticas e = Ordenamiento::quickSort(v, [](int a, int b) { return a < b; });
    CHECK(std::is_sorted(v.begin(), v.end()));
    CHECK(e.profundidadMaxima <= 20);
}

TEST(QuickSort_observador) {
    std::vector<int> v = {5, 1, 4, 2, 3};
    Ordenamiento::QuickSort<int> qs([](const int& a, const int& b) { return a < b; });
    int llamadas = 0;
    bool pivoteEnSuLugar = true;
    qs.observar([&](const std::vector<int>& arr, int inicio, int fin, int p) {
        llamadas++;
        for (int i = inicio; i < p; i++) if (arr[i] >= arr[p]) pivoteEnSuLugar = false;
        for (int i = p + 1; i <= fin; i++) if (arr[i] < arr[p]) pivoteEnSuLugar = false;
    });
    qs.ordenar(v);
    CHECK(v == std::vector<int>({1, 2, 3, 4, 5}));
    CHECK_EQ(static_cast<size_t>(llamadas), qs.estadisticas().particiones);
    CHECK(pivoteEnSuLugar);
}

TEST(QuickSort_estable) {
    std::vector<int> v = {21, 12, 22, 11, 23, 13};
    Ordenamiento::quickSortEstable(v, [](int a, int b) { return a / 10 < b / 10; });
    CHECK(v == std::vector<int>({12, 11, 13, 21, 22, 23}));
}

// =====================================================================
//  Busquedas
// =====================================================================
TEST(Busqueda_binaria) {
    std::vector<int> v = {2, 5, 8, 12, 16, 23, 38, 56, 72, 91};
    std::vector<Busqueda::Paso> pasos;
    auto buscar = [&v, &pasos](int x) {
        return Busqueda::binaria(v, [x](int e) { return e < x ? -1 : (e > x ? 1 : 0); }, &pasos);
    };
    CHECK_EQ(buscar(23), 5);
    CHECK(pasos.size() <= 4);                       // log2(10) redondeado arriba
    CHECK_EQ(pasos[0].medio, 4);
    CHECK_EQ(buscar(2), 0);
    CHECK_EQ(buscar(91), 9);
    CHECK_EQ(buscar(7), -1);
    CHECK_EQ(buscar(100), -1);
    CHECK_EQ(buscar(-3), -1);

    std::vector<int> vacio;
    CHECK_EQ(Busqueda::binaria(vacio, [](int) { return 0; }), -1);
}

TEST(Busqueda_limiteInferior) {
    std::vector<std::string> v = {"Almeida", "Alvarez", "Benitez", "Carvajal", "Castro", "Zambrano"};
    auto prefijo = [&v](const std::string& p) {
        return Busqueda::limiteInferior(v, [&p](const std::string& e) {
            std::string corte = e.substr(0, p.size());
            return corte < p ? -1 : (corte > p ? 1 : 0);
        });
    };
    CHECK_EQ(prefijo("Al"), 0);
    CHECK_EQ(prefijo("Ca"), 3);
    CHECK_EQ(prefijo("Bo"), 3);     // no existe: posicion donde iria
    CHECK_EQ(prefijo("Zz"), 6);     // despues de todos
}

TEST(Busqueda_lineal) {
    std::vector<int> v = {4, 8, 15, 16, 23, 42};
    int comparaciones = 0;
    CHECK_EQ(Busqueda::lineal(v, [](int e) { return e == 23 ? 0 : 1; }, comparaciones), 4);
    CHECK_EQ(comparaciones, 5);
    CHECK_EQ(Busqueda::lineal(v, [](int) { return 1; }, comparaciones), -1);
    CHECK_EQ(comparaciones, 6);
}

// =====================================================================
//  Tabla hash
// =====================================================================
TEST(TablaHash_operaciones) {
    TablaHash<int> t(5);
    t.insertar("uno", 1);
    t.insertar("dos", 2);
    t.insertar("uno", 11);                          // actualiza
    CHECK_EQ(t.getCantidad(), 2u);
    CHECK_EQ(*t.buscar("uno"), 11);
    CHECK(t.buscar("tres") == nullptr);
    CHECK(t.contiene("dos"));
    CHECK(t.eliminar("dos"));
    CHECK_FALSE(t.eliminar("dos"));
    CHECK_FALSE(t.contiene("dos"));
}

TEST(TablaHash_rehashYColisiones) {
    TablaHash<int> t(3);
    for (int i = 0; i < 40; i++) t.insertar("clave" + std::to_string(i), i);
    CHECK_EQ(t.getCantidad(), 40u);
    CHECK(t.factorCarga() <= 0.75);
    CHECK(t.getRehashes() > 0);
    for (int i = 0; i < 40; i++) CHECK_EQ(*t.buscar("clave" + std::to_string(i)), i);

    size_t enCubetas = 0;
    for (size_t c = 0; c < t.getCapacidad(); c++) enCubetas += t.clavesEnCubeta(c).size();
    CHECK_EQ(enCubetas, 40u);
    CHECK_EQ(t.colisiones(), t.getCantidad() - t.cubetasOcupadas());
    CHECK(t.cadenaMasLarga() >= 1);

    size_t comparaciones = 0;
    CHECK(t.buscar("clave7", comparaciones) != nullptr);
    CHECK(comparaciones >= 1 && comparaciones <= t.cadenaMasLarga());
}

TEST(TablaHash_djb2) {
    // djb2("") = 5381 ; djb2("a") = 5381 * 33 + 97 = 177670
    CHECK_EQ(TablaHash<int>::valorHash(""), static_cast<size_t>(5381));
    CHECK_EQ(TablaHash<int>::valorHash("a"), static_cast<size_t>(177670));
    TablaHash<int> t(13);
    CHECK_EQ(t.posicionDe("a"), static_cast<size_t>(177670 % 13));
}
