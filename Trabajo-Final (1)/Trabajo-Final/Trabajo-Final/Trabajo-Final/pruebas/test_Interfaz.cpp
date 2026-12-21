#include "mini_test.h"
#include "EscenaGrafo.h"
#include "soporte.h"
#include "Texto.h"
#include "Tabla.h"
#include "Estilo.h"
#include "Menu.h"
#include <sstream>

// =====================================================================
//  Texto: ancho visible en UTF-8 y con colores
// =====================================================================
TEST(Texto_ancho) {
    CHECK_EQ(Texto::ancho(""), 0u);
    CHECK_EQ(Texto::ancho("hola"), 4u);
    CHECK_EQ(Texto::ancho("Álgebra"), 7u);          // la Á ocupa 2 bytes pero 1 columna
    CHECK_EQ(Texto::ancho("──"), 2u);               // cada ─ ocupa 3 bytes
    CHECK_EQ(Texto::ancho("\033[1mhola\033[0m"), 4u);
    CHECK_EQ(Texto::sinColores("\033[38;2;1;2;3mok\033[0m"), "ok");
}

TEST(Texto_ajustarYRecortar) {
    CHECK_EQ(Texto::ajustar("ab", 5), "ab   ");
    CHECK_EQ(Texto::ajustar("ab", 5, Alineacion::DERECHA), "   ab");
    CHECK_EQ(Texto::ajustar("ab", 6, Alineacion::CENTRO), "  ab  ");
    CHECK_EQ(Texto::ajustar("Química", 8), "Química ");
    CHECK_EQ(Texto::recortar("abcdefgh", 5), "abcd…");
    CHECK_EQ(Texto::ancho(Texto::recortar("Métodos Numéricos", 6)), 6u);
    CHECK_EQ(Texto::recortar("abc", 3), "abc");
    CHECK_EQ(Texto::repetir("─", 3), "───");
}

TEST(Texto_envolverYNumeros) {
    std::vector<std::string> l = Texto::envolver("uno dos tres cuatro", 8);
    CHECK(l == std::vector<std::string>({"uno dos", "tres", "cuatro"}));
    CHECK(Texto::envolver("", 10).empty());
    CHECK_EQ(Texto::numeroConMiles(0), "0");
    CHECK_EQ(Texto::numeroConMiles(999), "999");
    CHECK_EQ(Texto::numeroConMiles(1234567), "1.234.567");
    CHECK_EQ(Texto::numeroConMiles(-4500), "-4.500");
    CHECK_EQ(Texto::numeroGrande(18446744073709551615ULL), "18.446.744.073.709.551.615");
    CHECK_EQ(Texto::decimal(0.456, 2), "0.46");
}

// =====================================================================
//  Estilo: sin colores (pruebas) no agrega codigos
// =====================================================================
TEST(Estilo_colores) {
    CHECK_FALSE(Estilo::coloresActivos());
    CHECK_EQ(Estilo::pintar("x", Tono::ROJO), "x");
    Estilo::activarColores(true);
    std::string pintado = Estilo::pintar("x", Tono::ROJO);
    Estilo::activarColores(false);
    CHECK(pintado != "x");
    CHECK_EQ(Texto::sinColores(pintado), "x");
}

// =====================================================================
//  Tabla
// =====================================================================
TEST(Tabla_imprimir) {
    Tabla t({"NRC", "Materia"});
    t.alinear(0, Alineacion::DERECHA).limitar(1, 6);
    t.agregarFila({"7", "Álgebra Lineal"});
    t.agregarSeparador();
    t.agregarFila({"10001"});                        // celdas que faltan quedan vacias
    std::ostringstream out;
    t.imprimir(out);
    const std::string s = out.str();
    CHECK_CONTAINS(s, "+-------+--------+");
    CHECK_CONTAINS(s, "|   NRC | Mater… |");
    CHECK_CONTAINS(s, "|     7 | Álgeb… |");
    CHECK_CONTAINS(s, "| 10001 |        |");
    CHECK_CONTAINS(s, "+-------+--------+");

    Tabla vacia({"A"});
    std::ostringstream o2;
    vacia.imprimir(o2);
    CHECK_CONTAINS(o2.str(), "(sin datos)");
}

// =====================================================================
//  Menu
// =====================================================================
TEST(Menu_ejecutar) {
    int llamadas = 0;
    Menu menu("PRUEBA", "Descripción");
    menu.seccion("GRUPO")
        .agregar("Sumar", "suma uno", [&llamadas] { llamadas++; })
        .submenu("Otro", "abre otro", [&llamadas] { llamadas += 10; })
        .salida("Salir");
    Consola k("1\n2\n7\n1\n0\n");
    menu.ejecutar();
    CHECK_EQ(llamadas, 12);
    const std::string s = k.texto();
    CHECK_CONTAINS(s, "PRUEBA");
    CHECK_NOT_CONTAINS(s, "GRUPO");
    CHECK_CONTAINS(s, "1. Sumar");
    CHECK_CONTAINS(s, "2. Otro");
    CHECK_CONTAINS(s, "0. Salir");
    CHECK_CONTAINS(s, "El valor debe estar entre 0 y 2");
}

TEST(Menu_mostrarConIds) {
    Menu menu("IDS");
    menu.agregar(42, "Cuarenta y dos").agregar(7, "Siete").salida("Volver", 99);
    { Consola k("2\n"); CHECK_EQ(menu.mostrar(), 7); }
    { Consola k("1\n"); CHECK_EQ(menu.mostrar(), 42); }
    { Consola k("0\n"); CHECK_EQ(menu.mostrar(), 99); }
}

TEST(Menu_opcionLargaNoSeCorta) {
    Menu menu("LARGO");
    menu.agregar(1, "Registrar vacaciones o feriado local", "Rango de fechas").salida("Volver", 0);
    Consola k("0\n");
    menu.mostrar();
    CHECK_CONTAINS(k.texto(), "1. Registrar vacaciones o feriado local");
}

// =====================================================================
//  EscenaGrafo (datos de la animacion de Dijkstra)
// =====================================================================
TEST(EscenaGrafo_ruta) {
    EscenaGrafo e;
    e.agregarNodo("A", "Uno"); e.agregarNodo("B", "Dos"); e.agregarNodo("C", "Tres"); e.agregarNodo("D", "Sola");
    e.agregarArista("A", "B", 100);
    e.agregarArista("B", "C", 100);
    e.agregarArista("A", "C", 500);
    e.agregarArista("A", "D", 10, EstadoArista::CERRADA);   // se dibuja, pero Dijkstra no la usa
    e.calcularPosiciones();
    for (const NodoEscena& n : e.nodos) CHECK(n.x >= 0 && n.x <= 1 && n.y >= 0 && n.y <= 1);

    e.calcularRuta("A", "C");
    CHECK(e.ruta == std::vector<int>({0, 1, 2}));
    CHECK_EQ(e.distancia[2], 200);
    CHECK_EQ(e.pesoEntre(1, 2), 100);
    CHECK_EQ(e.pesoEntre(0, 3), -1);                         // cerrada

    e.calcularRuta("A", "D");
    CHECK(e.ruta.empty());
    CHECK(e.distancia[3] == Grafo::INFINITO);
}

TEST(EscenaGrafo_posicionesFijas) {
    EscenaGrafo e;
    e.agregarNodo("A", "Uno", 0.1, 0.2);
    e.agregarNodo("B", "Dos", 0.9, 0.8);
    e.agregarArista("A", "B", 50);
    e.calcularPosiciones();                                  // todas fijas: no se mueven
    CHECK(e.nodos[0].fijo);
    CHECK(e.nodos[0].x == 0.1 && e.nodos[1].y == 0.8);
}
