#include "mini_test.h"
#include "fixture.h"
#include "MapaCampus.h"

// =====================================================================
//  MapaCampus (grafo ponderado del campus + Dijkstra)
// =====================================================================
TEST(MapaCampus_validaciones) {
    CHECK(MapaCampus::validarCodigo("BQA"));
    CHECK(MapaCampus::validarCodigo("B1"));
    CHECK_FALSE(MapaCampus::validarCodigo("B"));          // muy corto
    CHECK_FALSE(MapaCampus::validarCodigo("BLOQUE"));     // muy largo
    CHECK_FALSE(MapaCampus::validarCodigo("bqa"));        // minusculas
    CHECK_FALSE(MapaCampus::validarCodigo("B-A"));
    CHECK(MapaCampus::validarMetros(1));
    CHECK(MapaCampus::validarMetros(3000));
    CHECK_FALSE(MapaCampus::validarMetros(0));
    CHECK_FALSE(MapaCampus::validarMetros(3001));
    CHECK_EQ(MapaCampus::minutosCaminando(0), 0);
    CHECK_EQ(MapaCampus::minutosCaminando(1), 1);
    CHECK_EQ(MapaCampus::minutosCaminando(75), 1);
    CHECK_EQ(MapaCampus::minutosCaminando(76), 2);       // se redondea hacia arriba
}

TEST(MapaCampus_lugaresConAulas) {
    for (const char* c : {"BQA", "BQB", "BQC", "BQD", "BQG", "BQH", "LAB"}) CHECK(MapaCampus::tieneAulas(c));
    for (const char* c : {"ENT", "PAR", "ADM", "BIB", "BAR", "CIN", ""}) CHECK_FALSE(MapaCampus::tieneAulas(c));
}

TEST(MapaCampus_puntosYCaminos) {
    MapaCampus m;
    CHECK(m.estaVacio());
    CHECK(m.agregarPunto("BQA", "Bloque A"));
    CHECK(m.agregarPunto("BIB", "Biblioteca"));
    CHECK_FALSE(m.agregarPunto("BQA", "Repetido"));
    CHECK_FALSE(m.agregarPunto("xx", "Codigo invalido"));
    CHECK_FALSE(m.agregarPunto("LAB", "L@b"));            // nombre invalido
    CHECK_EQ(m.nombreDe("BIB"), "Biblioteca");
    CHECK_EQ(m.nombreDe("ZZZ"), "");

    CHECK(m.agregarCamino("BQA", "BIB", 120) == ResultadoCamino::AGREGADO);
    CHECK(m.agregarCamino("BIB", "BQA", 80) == ResultadoCamino::YA_EXISTE);
    CHECK(m.agregarCamino("BQA", "BQA", 10) == ResultadoCamino::MISMO_PUNTO);
    CHECK(m.agregarCamino("BQA", "ZZZ", 10) == ResultadoCamino::PUNTO_INEXISTENTE);
    CHECK(m.agregarPunto("LAB", "Laboratorios"));
    CHECK(m.agregarCamino("BQA", "LAB", 0) == ResultadoCamino::METROS_INVALIDOS);
    CHECK(m.agregarCamino("BQA", "LAB", 5000) == ResultadoCamino::METROS_INVALIDOS);
    CHECK_EQ(m.metrosDirectos("BIB", "BQA"), 120);
    CHECK_EQ(m.caminos().size(), 1u);
    CHECK_EQ(m.caminosDesde("BQA").size(), 1u);
    CHECK(m.eliminarCamino("BIB", "BQA"));
    CHECK_FALSE(m.eliminarCamino("BIB", "BQA"));
    CHECK_EQ(m.metrosDirectos("BQA", "BIB"), -1);
}

TEST(MapaCampus_cargarYRuta) {
    ArchivosTemporales tmp;
    campusBasico();
    MapaCampus m;
    CHECK_EQ(m.cargar(std::string(ArchivosTemporales::prefijo()) + "campus.txt"), 0);
    CHECK_EQ(m.getPuntos().size(), 5u);
    CHECK_EQ(m.caminos().size(), 5u);

    RutaCampus r = m.ruta("BQA", "BQD");
    CHECK(r.existe);
    CHECK_EQ(r.metrosTotales, 250);                       // A-B-C-D y no el directo de 700
    CHECK(r.codigos == std::vector<std::string>({"BQA", "BQB", "BQC", "BQD"}));
    CHECK(r.metrosPorTramo == std::vector<int>({100, 100, 50}));
    CHECK_EQ(r.minutos, 4);

    RutaCampus ac = m.ruta("BQA", "BQC");
    CHECK_EQ(ac.metrosTotales, 200);                      // por B mejor que el directo (500)

    CHECK_FALSE(m.ruta("BQA", "BQE").existe);             // E esta aislado
    CHECK_FALSE(m.ruta("BQA", "ZZZ").existe);
    RutaCampus mismo = m.ruta("BQB", "BQB");
    CHECK(mismo.existe);
    CHECK_EQ(mismo.metrosTotales, 0);
}

TEST(MapaCampus_posicionesEnElPlano) {
    ArchivosTemporales tmp;
    ArchivosTemporales::escribir("campus.txt",
        "P,BQA,Bloque A,30,15\n"
        "P,BQB,Bloque B\n"              // sin posicion: sigue siendo valido
        "P,BQC,Bloque C,101,10\n"       // fuera de 0-100
        "P,BQD,Bloque D,a,10\n");
    MapaCampus m;
    const std::string archivo = std::string(ArchivosTemporales::prefijo()) + "campus.txt";
    CHECK_EQ(m.cargar(archivo), 2);
    CHECK_EQ(m.getPuntos()[0].x, 30);
    CHECK_EQ(m.getPuntos()[0].y, 15);
    CHECK_EQ(m.getPuntos()[1].x, -1);
    CHECK(m.guardar(archivo));
    CHECK_CONTAINS(ArchivosTemporales::leer("campus.txt"), "P,BQA,Bloque A,30,15\n");
    CHECK_CONTAINS(ArchivosTemporales::leer("campus.txt"), "P,BQB,Bloque B\n");
}

TEST(MapaCampus_archivoInvalidoYGuardar) {
    ArchivosTemporales tmp;
    ArchivosTemporales::escribir("campus.txt",
        "P,BQA,Bloque A\n"
        "P,BQB,Bloque B\n"
        "P,BQA,Repetido\n"            // duplicado
        "X,BQC,Tipo desconocido\n"    // tipo invalido
        "C,BQA,BQB,abc\n"             // metros no numericos
        "C,BQA,ZZZ,10\n"              // punto inexistente
        "C,BQA,BQB,90\n"              // valido
        "C,BQB,BQA,40\n");            // repetido
    MapaCampus m;
    const std::string archivo = std::string(ArchivosTemporales::prefijo()) + "campus.txt";
    CHECK_EQ(m.cargar(archivo), 5);
    CHECK_EQ(m.metrosDirectos("BQA", "BQB"), 90);

    CHECK(m.guardar(archivo));
    MapaCampus otro;
    CHECK_EQ(otro.cargar(archivo), 0);
    CHECK_EQ(otro.getPuntos().size(), 2u);
    CHECK_EQ(otro.metrosDirectos("BQB", "BQA"), 90);
    CHECK_FALSE(m.guardar("carpeta_que_no_existe_ut/campus.txt"));
    CHECK_EQ(MapaCampus().cargar("no_existe_ut.txt"), 0);
}

// =====================================================================
//  Cursos con lugar del campus
// =====================================================================
TEST(Controlador_cursosConBloque) {
    ArchivosTemporales tmp;
    {   // se carga el bloque; un bloque inexistente invalida la linea
        datosBasicos();
        campusBasico();
        ArchivosTemporales::escribir("cursos.txt",
            "10001,ALGE101,0605293885,LUNES,420,540,BQA\n"
            "10002,EDIF201,0605293885,LUNES,540,660,BQD\n"
            "10003,CALC101,1710034065,MARTES,420,540,ZZZ\n");
        Consola k;
        Controlador c = crear();
        CHECK_EQ(c.getCursos().getTamanio(), 2u);
        CHECK_EQ(buscarCurso(c, "10001")->getCodigoBloque(), "BQA");
        CHECK_CONTAINS(k.texto(), "1 línea(s) inválida(s)");
    }
    {   // crear curso con campus: pide el lugar y lo guarda como septima columna
        ArchivosTemporales::borrar();
        datosSinCursos();
        campusBasico();
        Controlador c = crear();
        Consola k("4\n1\n20555\n1\n1\n3\ns\n");     // Algebra, prof 1, NRC, Lunes, franja 1, Bloque C
        c.crearCursoConNrc();
        CHECK_CONTAINS(k.texto(), "Lugar del campus donde se dicta");
        CHECK_CONTAINS(k.texto(), "Lugar    Bloque C");
        CHECK_EQ(ArchivosTemporales::leer("cursos.txt"), "20555,ALGE101,0605293885,LUNES,420,540,BQC\n");
    }
    {   // solo se ofrecen lugares con aulas: la entrada no aparece y no ocupa numero
        ArchivosTemporales::borrar();
        datosSinCursos();
        ArchivosTemporales::escribir("campus.txt", "P,ENT,Entrada principal\nP,BQA,Bloque A\nP,LAB,Laboratorios\n");
        Controlador c = crear();
        Consola k("4\n1\n20555\n1\n1\n2\ns\n");
        c.crearCursoConNrc();
        CHECK_NOT_CONTAINS(k.texto(), "Entrada principal");
        CHECK_EQ(ArchivosTemporales::leer("cursos.txt"), "20555,ALGE101,0605293885,LUNES,420,540,LAB\n");
    }
    {   // cancelar al elegir el lugar no crea nada
        ArchivosTemporales::borrar();
        datosSinCursos();
        campusBasico();
        Controlador c = crear();
        Consola k("4\n1\n20555\n1\n1\n0\n");
        c.crearCursoConNrc();
        CHECK(c.getCursos().estaVacia());
    }
}

// =====================================================================
//  Recorrido del dia (Dijkstra entre clases seguidas)
// =====================================================================
TEST(Controlador_verRecorridoDelDia) {
    ArchivosTemporales tmp;
    datosBasicos();
    campusBasico();
    {   // Lunes: 10001 en A (07-09) y 10002 en D (09-11): 250 m, 4 min, llega antes
        ArchivosTemporales::escribir("cursos.txt",
            "10001,ALGE101,0605293885,LUNES,420,540,BQA\n"
            "10002,EDIF201,0605293885,LUNES,540,660,BQD\n");
        Controlador c = crear();
        Consola k("0605293885\n1\n");
        c.verRecorridoDelDia();
        std::string s = k.texto();
        CHECK_CONTAINS(s, "caminata 250 m · 4 min");
        CHECK_CONTAINS(s, "BQA -> BQB -> BQC -> BQD");
        CHECK_CONTAINS(s, "Llega puntual, dentro de los 10 min de tolerancia");
        CHECK_CONTAINS(s, "no tiene problemas");
    }
    {   // camino de 1500 m (20 min): llegaria con atraso
        ArchivosTemporales::escribir("campus.txt", "P,BQA,Bloque A\nP,BQB,Bloque B\nC,BQA,BQB,1500\n");
        ArchivosTemporales::escribir("cursos.txt",
            "10001,ALGE101,0605293885,LUNES,420,540,BQA\n"
            "10002,EDIF201,0605293885,LUNES,540,660,BQB\n");
        Controlador c = crear();
        Consola k("0605293885\n1\n");
        c.verRecorridoDelDia();
        CHECK_CONTAINS(k.texto(), "Llegaría con ATRASO: necesita 20 min y solo tiene 10.");
        CHECK_CONTAINS(k.texto(), "1 traslado(s) con problemas");
    }
    {   // lugares sin camino entre si
        ArchivosTemporales::escribir("campus.txt", "P,BQA,Bloque A\nP,BQB,Bloque B\n");
        Controlador c = crear();
        Consola k("0605293885\n1\n");
        c.verRecorridoDelDia();
        CHECK_CONTAINS(k.texto(), "No existe un camino entre esos lugares.");
    }
    {   // sin clases ese dia, cancelar
        Controlador c = crear();
        { Consola k("0605293885\n3\n"); c.verRecorridoDelDia(); CHECK_CONTAINS(k.texto(), "No tiene clases el Miércoles."); }
        { Consola k("0605293885\n0\n"); c.verRecorridoDelDia(); CHECK_NOT_CONTAINS(k.texto(), "caminata"); }
        { Consola k("0\n"); c.verRecorridoDelDia(); }
    }
    {   // cursos sin lugar
        ArchivosTemporales::borrar();
        datosBasicos();
        Controlador c = crear();
        Consola k("0605293885\n1\n");
        c.verRecorridoDelDia();
        CHECK_CONTAINS(k.texto(), "Sin lugar registrado");
    }
}

// =====================================================================
//  Laboratorio de grafos
// =====================================================================
TEST(Controlador_verRutaMasCorta) {
    ArchivosTemporales tmp;
    campusBasico();
    Controlador c = crear();
    {   // A -> D: 250 m por B y C, el directo (700) es mas largo
        Consola k("1\n4\n");
        c.verRutaMasCorta();
        std::string s = k.texto();
        CHECK_CONTAINS(s, "Bloque A  →  Bloque D");
        CHECK_CONTAINS(s, "100 m");
        CHECK_CONTAINS(s, "50 m");
        CHECK_CONTAINS(s, "Distancia total: 250 m");
        CHECK_CONTAINS(s, "700 m (más largo)");
    }
    {   // sin camino, mismo lugar y cancelar
        { Consola k("1\n5\n"); c.verRutaMasCorta(); CHECK_CONTAINS(k.texto(), "No existe ningún camino"); }
        { Consola k("2\n2\n"); c.verRutaMasCorta(); CHECK_CONTAINS(k.texto(), "la distancia es 0 m"); }
        { Consola k("0\n"); c.verRutaMasCorta(); CHECK_NOT_CONTAINS(k.texto(), "Distancia total"); }
    }
}

// =====================================================================
//  Laboratorio de estructuras: cada pantalla con datos reales
// =====================================================================
TEST(Controlador_laboratorioBusquedaYOrden) {
    ArchivosTemporales tmp;
    datosBasicos();
    Controlador c = crear();
    {   // binaria por NRC: 10002 esta en el medio, se halla en 1 paso
        Consola k("10002\n");
        c.buscarCursoBinario();
        CHECK_CONTAINS(k.texto(), "¡Encontrado!");
        CHECK_CONTAINS(k.texto(), "Búsqueda binaria: 1 comparación(es)");
    }
    {   Consola k("99999\n");
        c.buscarCursoBinario();
        CHECK_CONTAINS(k.texto(), "El NRC 99999 no existe.");
    }
    {   // prefijo de apellido sin importar tildes ni mayusculas
        Consola k("toa\n");
        c.buscarDocentePorApellido();
        CHECK_CONTAINS(k.texto(), "Toa Orejuela");
        CHECK_CONTAINS(k.texto(), "1 coincidencia(s).");
    }
    {   Consola k("Zz\n");
        c.buscarDocentePorApellido();
        CHECK_CONTAINS(k.texto(), "Ningún apellido empieza con");
    }
    {   // QuickSort descendente por NRC
        Consola k("1\n2\n");
        c.listarCursosQuickSort();
        std::string s = k.texto();
        CHECK(s.find("10003 |") < s.find("10001 |"));
        CHECK_CONTAINS(s, "Estadísticas de QuickSort");
    }
    {   Consola k("1\n");
        c.listarDocentesQuickSort();
        CHECK(k.texto().find("Almeida") < k.texto().find("Toa Orejuela"));
    }
    {   Consola k;
        c.verParticionesQuickSort();
        CHECK_CONTAINS(k.texto(), "final");
        CHECK_CONTAINS(k.texto(), "Particiones");
    }
    {   Consola k;
        c.verArbolProyecto();
        CHECK_CONTAINS(k.texto(), "└── ");
        CHECK_CONTAINS(k.texto(), "NRC 10001 · Lunes 07:00 - 09:00");
    }
    {   Consola k("10003\n");
        c.buscarEnArbol();
        CHECK_CONTAINS(k.texto(), "coincidencia(s)");
    }
}

TEST(Controlador_tablasHash) {
    ArchivosTemporales tmp;
    datosBasicos();
    Controlador c = crear();
    {   Consola k("1710034065\n");
        c.buscarDocenteHash();
        CHECK_NOT_CONTAINS(k.texto(), "Hash djb2");
        CHECK_CONTAINS(k.texto(), "Almeida");
        CHECK_CONTAINS(k.texto(), "Docente encontrado.");
    }
    {   Consola k("1710034073\n");          // cedula valida que no esta registrada
        c.buscarDocenteHash();
        CHECK_CONTAINS(k.texto(), "No hay ningún docente con la cédula 1710034073.");
    }
    {   Consola k("10002\n");
        c.buscarCursoHash();
        CHECK_NOT_CONTAINS(k.texto(), "Cálculo de la posición");
        CHECK_CONTAINS(k.texto(), "NRC 10002 encontrado.");
        CHECK_CONTAINS(k.texto(), "Búsqueda lineal: 2 comparación(es)");
    }
    {   Consola k("99999\n");
        c.buscarCursoHash();
        CHECK_CONTAINS(k.texto(), "El NRC 99999 no existe.");
    }
    {   Consola k("1\n0\n" "2\n0\n" "0\n");
        c.menuTablasHash();
        CHECK_CONTAINS(k.texto(), "Buscar docente por cédula");
        CHECK_CONTAINS(k.texto(), "Buscar curso por NRC");
    }
}

TEST(Controlador_menuEstructuras) {
    ArchivosTemporales tmp;
    datosBasicos();
    Controlador c = crear();
    // Entra a cada submenu y vuelve
    Consola k("1\n0\n" "2\n0\n" "3\n0\n" "4\n0\n" "5\n0\n" "0\n");
    c.menuEstructuras();
    std::string s = k.texto();
    CHECK_CONTAINS(s, "ESTRUCTURA DE DATOS SEGUNDO PARCIAL");
    CHECK_CONTAINS(s, "TABLAS HASH");
    CHECK_NOT_CONTAINS(s, "Abrir un camino");
    CHECK_NOT_CONTAINS(s, "Cerrar un camino");
    CHECK_CONTAINS(s, "BUSQUEDA BINARIA");
    CHECK_CONTAINS(s, "QUICKSORT");
    CHECK_CONTAINS(s, "GRAFOS CON DIJKSTRA");
    CHECK_CONTAINS(s, "ÁRBOL N-ARIO");
}
