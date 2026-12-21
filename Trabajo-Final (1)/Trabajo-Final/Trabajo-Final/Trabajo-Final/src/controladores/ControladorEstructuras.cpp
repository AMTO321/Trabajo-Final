// Busquedas y ordenamientos: tablas hash, busqueda binaria, QuickSort y arbol n-ario.
// Cada pantalla usa los datos reales del sistema y muestra COMO trabaja la estructura.
#include "controlador.h"
#include "validacion.h"
#include "Entrada.h"
#include "Menu.h"
#include "Pantalla.h"
#include "Tabla.h"
#include "Ordenamiento.h"
#include "BusquedaBinaria.h"
#include "ArbolNario.h"
#include "VentanaArbol.h"
#include <iostream>
#include <cmath>
#include <sstream>

namespace {

// Los NRC no tienen ceros a la izquierda: comparar por longitud y luego como texto
// equivale a compararlos como numeros ("9" < "10").
int compararNrc(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    if (a == b) return 0;
    return a < b ? -1 : 1;
}

int signo(int valor) { return (valor > 0) - (valor < 0); }

std::string sinTildes(const std::string& texto) {
    static const char* PARES[][2] = {{"á", "a"}, {"é", "e"}, {"í", "i"}, {"ó", "o"}, {"ú", "u"}, {"ü", "u"},
                                     {"Á", "A"}, {"É", "E"}, {"Í", "I"}, {"Ó", "O"}, {"Ú", "U"}, {"Ü", "U"},
                                     {"ñ", "n"}, {"Ñ", "N"}};
    std::string r = texto;
    for (const auto& par : PARES) {
        size_t pos;
        while ((pos = r.find(par[0])) != std::string::npos) r.replace(pos, std::string(par[0]).size(), par[1]);
    }
    return r;
}

// Clave de orden para apellidos: sin tildes y en mayusculas ("Álvarez" -> "ALVAREZ")
std::string claveApellido(const std::string& texto) { return Validacion::aMayusculas(sinTildes(texto)); }

// Peor caso de la busqueda binaria: floor(log2 n) + 1 comparaciones
int maximoPasosBinaria(size_t n) {
    int pasos = 0;
    while (n > 0) { pasos++; n /= 2; }
    return pasos;
}

// Dibuja el arreglo resaltando el rango [izq, der] y el medio de un paso de la busqueda binaria
std::string celdasBusqueda(const std::vector<std::string>& valores, int izq, int der, int medio) {
    std::string linea;
    for (int i = 0; i < static_cast<int>(valores.size()); i++) {
        const std::string celda = " " + valores[i] + " ";
        if (i == medio) linea += Estilo::negrita("[" + valores[i] + "]", Tono::AMARILLO);
        else if (i >= izq && i <= der) linea += Estilo::pintar(celda, Tono::AZUL);
        else linea += Estilo::pintar(celda, Tono::BORDE);
    }
    return linea;
}

const size_t MAXIMO_CELDAS_VISIBLES = 12;

// Muestra el arbol en una ventana grafica aparte (solo en el programa real, no en las pruebas)
void abrirVentanaArbol(const ArbolNario& arbol, const std::string& titulo, const std::string& resaltar) {
    if (!Pantalla::esInteractiva()) return;
    Pantalla::lineaEnBlanco();
    if (VentanaArbol::abrir(arbol, titulo, resaltar)) {
        Pantalla::info("Árbol abierto en otra ventana: clic en un nodo para abrir o cerrar sus ramas (Esc la cierra).");
    } else {
        Pantalla::aviso("No se pudo abrir la ventana gráfica. Ejecute el programa desde una sesión de escritorio.");
    }
}

}

// =====================================================================================
//  Menu
// =====================================================================================

void Controlador::menuEstructuras() {
    Menu menu("estructura de datos segundo parcial",
              " ");
    menu.submenu("QuickSort", " ", [this] { menuQuickSort(); })
        .submenu("Árbol n-ario", " ", [this] { menuArbol(); })
        .submenu("Grafos con Dijkstra", " ", [this] { menuGrafos(); })
        .submenu("Búsqueda binaria", " ", [this] { menuBusquedaBinaria(); })
        .submenu("Tablas hash", " ", [this] { menuTablasHash(); })
        .salida("Volver");
    menu.ejecutar();
}

// =====================================================================================
//  Tablas hash
// =====================================================================================

namespace {

// Muestra el estado de la tabla hash despues de una busqueda
template <typename V>
void mostrarEstadoHash(const TablaHash<V>& tabla) {
    Pantalla::lineaEnBlanco();
    Pantalla::tarjetas({{"Elementos", std::to_string(tabla.getCantidad())},
                        {"Cubetas", std::to_string(tabla.getCapacidad())},
                        {"Factor de carga", Texto::decimal(tabla.factorCarga(), 2)},
                        {"Colisiones", std::to_string(tabla.colisiones())},
                        {"Cadena más larga", std::to_string(tabla.cadenaMasLarga())},
                        {"Rehashes", std::to_string(tabla.getRehashes())}});
}

}

void Controlador::menuTablasHash() {
    Menu menu("Tablas hash", "");
    menu.agregar("Buscar docente por cédula", " ", [this] { buscarDocenteHash(); })
        .salida("Volver");
    menu.ejecutar();
}

void Controlador::buscarDocenteHash() {
    Pantalla::titulo("Tabla hash de docentes por cédula");
    if (profesores.estaVacia()) { Pantalla::aviso("No hay profesores registrados."); return; }

    std::string cedula;
    if (!Entrada::pedirTexto("Cédula a buscar (0 = volver): ", cedula, [](const std::string& c) -> std::string {
            return Validacion::validarCedula(c) ? "" : "La cédula ingresada no es válida (10 dígitos, provincia y dígito verificador).";
        })) return;

    Profesor* const* encontrado = indiceProfesores.buscar(cedula);
    mostrarEstadoHash(indiceProfesores);

    int comparacionesLineal = 0;
    Busqueda::lineal(profesores.aVector(), [&cedula](const Profesor& p) { return p.getCedula() == cedula ? 0 : 1; },
                     comparacionesLineal);
    Pantalla::dato("Búsqueda lineal", std::to_string(comparacionesLineal) + " comparación(es) en la lista");

    if (!encontrado) {
        Pantalla::error("No hay ningún docente con la cédula " + cedula + ".");
        return;
    }
    const Profesor& p = **encontrado;
    Tabla tabla({"Cédula", "Apellidos", "Nombres", "Cursos"});
    tabla.agregarFila({p.getCedula(), p.getApellidos(), p.getNombres(),
                       std::to_string(cursosDelProfesor(p.getCedula()).size())});
    tabla.imprimir();
    Pantalla::exito("Docente encontrado.");
}

void Controlador::buscarCursoHash() {
    Pantalla::titulo("Tabla hash de cursos por NRC");
    if (cursos.estaVacia()) { Pantalla::aviso("No hay cursos registrados."); return; }

    std::string nrc;
    if (!Entrada::pedirTexto("NRC a buscar (0 = volver): ", nrc, [](const std::string& n) -> std::string {
            return Validacion::validarNrc(n) ? "" : "El NRC debe ser un número de 1 a 9 cifras sin ceros a la izquierda.";
        })) return;

    Aula* const* encontrado = indiceCursos.buscar(nrc);
    mostrarEstadoHash(indiceCursos);

    int comparacionesLineal = 0;
    Busqueda::lineal(cursos.aVector(), [&nrc](const Aula& a) { return a.getNrc() == nrc ? 0 : 1; },
                     comparacionesLineal);
    Pantalla::dato("Búsqueda lineal", std::to_string(comparacionesLineal) + " comparación(es) en la lista");

    if (!encontrado) {
        Pantalla::error("El NRC " + nrc + " no existe.");
        return;
    }
    Pantalla::exito("NRC " + nrc + " encontrado.");
    imprimirCursos({**encontrado});
}

// =====================================================================================
//  Busqueda binaria
// =====================================================================================

void Controlador::menuBusquedaBinaria() {
    Menu menu("Busqueda binaria", "");
    menu.agregar("Buscar curso por NRC", " ", [this] { buscarCursoBinario(); })
        .salida("Volver");
    menu.ejecutar();
}

std::vector<Aula> Controlador::cursosOrdenadosPorNrc() const {
    std::vector<Aula> v = cursos.aVector();
    Ordenamiento::quickSort(v, [](const Aula& a, const Aula& b) { return compararNrc(a.getNrc(), b.getNrc()) < 0; });
    return v;
}

void Controlador::buscarCursoBinario() {
    Pantalla::titulo("Búsqueda binaria de curso por NRC");
    if (cursos.estaVacia()) { Pantalla::aviso("No hay cursos registrados."); return; }

    std::string nrc;
    if (!Entrada::pedirTexto("NRC a buscar (0 = volver): ", nrc, [](const std::string& n) -> std::string {
            return Validacion::validarNrc(n) ? "" : "El NRC debe ser un número de 1 a 9 cifras sin ceros a la izquierda.";
        })) return;

    const std::vector<Aula> ordenados = cursosOrdenadosPorNrc();
    std::vector<std::string> valores;
    for (const Aula& a : ordenados) valores.push_back(a.getNrc());

    std::vector<Busqueda::Paso> pasos;
    const int pos = Busqueda::binaria(ordenados, [&nrc](const Aula& a) { return compararNrc(a.getNrc(), nrc); }, &pasos);

    Pantalla::subtitulo("Arreglo ordenado con QuickSort (" + std::to_string(valores.size()) + " NRC)");
    Tabla tabla({"Paso", "izq", "der", "medio", "v[medio]", "Decisión"});
    for (int c = 0; c < 4; c++) tabla.alinear(c, Alineacion::DERECHA);
    for (size_t i = 0; i < pasos.size(); i++) {
        const Busqueda::Paso& p = pasos[i];
        std::string decision;
        switch (signo(p.comparacion)) {
            case 0:  decision = Estilo::pintar("¡Encontrado!", Tono::VERDE); break;
            case -1: decision = valores[p.medio] + " < " + nrc + " → mitad derecha"; break;
            default: decision = valores[p.medio] + " > " + nrc + " → mitad izquierda"; break;
        }
        tabla.agregarFila({std::to_string(i + 1), std::to_string(p.izquierda), std::to_string(p.derecha),
                           std::to_string(p.medio), valores[p.medio], decision});
    }
    tabla.imprimir();

    if (valores.size() <= MAXIMO_CELDAS_VISIBLES) {
        Pantalla::subtitulo("Así se reduce el rango");
        for (size_t i = 0; i < pasos.size(); i++) {
            std::cout << "  " << Estilo::tenue("paso " + std::to_string(i + 1) + " ")
                      << celdasBusqueda(valores, pasos[i].izquierda, pasos[i].derecha, pasos[i].medio) << "\n";
        }
    }

    int comparacionesLineal = 0;
    Busqueda::lineal(ordenados, [&nrc](const Aula& a) { return compararNrc(a.getNrc(), nrc); }, comparacionesLineal);
    Pantalla::lineaEnBlanco();
    Pantalla::dato("Búsqueda binaria", std::to_string(pasos.size()) + " comparación(es)  (peor caso ⌊log2 n⌋ + 1 = " +
                   std::to_string(maximoPasosBinaria(valores.size())) + ")");
    Pantalla::dato("Búsqueda lineal", std::to_string(comparacionesLineal) + " comparación(es)");

    if (pos < 0) {
        Pantalla::error("El NRC " + nrc + " no existe.");
        return;
    }
    Pantalla::exito("NRC " + nrc + " encontrado en la posición " + std::to_string(pos) + ".");
    imprimirCursos({ordenados[pos]});
}

void Controlador::buscarDocentePorApellido() {
    Pantalla::titulo("Búsqueda binaria de docentes por apellido",
                     "Escriba el inicio del apellido (por ejemplo \"Al\"). Se halla el primer apellido que "
                     "no va antes que el prefijo y desde ahí se recorren las coincidencias.");
    if (profesores.estaVacia()) { Pantalla::aviso("No hay profesores registrados."); return; }

    std::string prefijo;
    if (!Entrada::pedirTexto("Inicio del apellido (0 = volver): ", prefijo, [](const std::string& t) -> std::string {
            return Validacion::soloLetras(t) && Texto::ancho(t) <= 30 ? "" : "Escriba solo letras (máximo 30).";
        })) return;
    const std::string clave = claveApellido(prefijo);

    std::vector<Profesor> ordenados = profesores.aVector();
    Ordenamiento::quickSort(ordenados, [](const Profesor& a, const Profesor& b) {
        return claveApellido(a.nombreCompleto()) < claveApellido(b.nombreCompleto());
    });
    auto comparar = [&clave](const Profesor& p) {
        const std::string inicio = claveApellido(p.getApellidos()).substr(0, clave.size());
        return inicio < clave ? -1 : (inicio > clave ? 1 : 0);
    };

    std::vector<Busqueda::Paso> pasos;
    const int inicio = Busqueda::limiteInferior(ordenados, comparar, &pasos);
    std::vector<Profesor> encontrados;
    for (int i = inicio; i < static_cast<int>(ordenados.size()) && comparar(ordenados[i]) == 0; i++) {
        encontrados.push_back(ordenados[i]);
    }

    Pantalla::dato("Docentes ordenados", std::to_string(ordenados.size()));
    Pantalla::dato("Pasos binarios", std::to_string(pasos.size()) + "  (primer candidato en la posición " +
                   std::to_string(inicio) + ")");
    if (encontrados.empty()) {
        Pantalla::aviso("Ningún apellido empieza con \"" + prefijo + "\".");
        return;
    }
    Tabla tabla({"Cédula", "Apellidos", "Nombres"});
    for (const Profesor& p : encontrados) tabla.agregarFila({p.getCedula(), p.getApellidos(), p.getNombres()});
    tabla.imprimir();
    Pantalla::exito(std::to_string(encontrados.size()) + " coincidencia(s).");
}

// =====================================================================================
//  QuickSort
// =====================================================================================

void Controlador::menuQuickSort() {
    Menu menu("Quicksort", " ");
    menu.agregar("Ordenar docentes", " ", [this] { listarDocentesQuickSort(); })
        .agregar("Ordenar cursos", " ", [this] { listarCursosQuickSort(); })
        .salida("Volver");
    menu.ejecutar();
}

namespace {
void mostrarEstadisticas(const Ordenamiento::Estadisticas& e, size_t n) {
    Pantalla::lineaEnBlanco();
    Pantalla::caja("Estadísticas de QuickSort", {
        "Elementos (n)        " + std::to_string(n),
        "Comparaciones        " + std::to_string(e.comparaciones) +
            Estilo::tenue("   (referencia n·log2 n ≈ " +
                          Texto::decimal(n > 1 ? n * std::log2(static_cast<double>(n)) : 0.0, 1) + ")"),
        "Intercambios         " + std::to_string(e.intercambios),
        "Particiones          " + std::to_string(e.particiones),
        "Profundidad máxima   " + std::to_string(e.profundidadMaxima),
    }, Tono::ACUA);
}
}

void Controlador::listarCursosQuickSort() {
    Pantalla::titulo("Ordenar cursos con QuickSort");
    if (cursos.estaVacia()) { Pantalla::aviso("No hay cursos registrados."); return; }

    const int criterio = Entrada::elegir("Criterio de orden", {"Código NRC", "Nombre de la materia",
                                         "Apellido del docente", "Día y hora de clase", "Lugar del campus"});
    if (criterio == 0) return;
    const int sentido = Entrada::elegir("Sentido", {"Ascendente (A → Z, 0 → 9)", "Descendente (Z → A, 9 → 0)"});
    if (sentido == 0) return;
    const bool descendente = (sentido == 2);

    std::function<bool(const Aula&, const Aula&)> menor;
    switch (criterio) {
        case 1: menor = [](const Aula& a, const Aula& b) { return compararNrc(a.getNrc(), b.getNrc()) < 0; }; break;
        case 2: menor = [this](const Aula& a, const Aula& b) {
                    return nombreMateria(a.getIdMateria()) < nombreMateria(b.getIdMateria()); }; break;
        case 3: menor = [this](const Aula& a, const Aula& b) {
                    return nombreProfesor(a.getCedulaProfesor()) < nombreProfesor(b.getCedulaProfesor()); }; break;
        case 4: menor = [](const Aula& a, const Aula& b) {
                    if (a.getDia() != b.getDia()) return a.getDia() < b.getDia();
                    return a.getHorario().getHoraInicioMinutos() < b.getHorario().getHoraInicioMinutos(); }; break;
        default: menor = [this](const Aula& a, const Aula& b) {
                    return nombreBloque(a.getCodigoBloque()) < nombreBloque(b.getCodigoBloque()); }; break;
    }
    std::vector<Aula> v = cursos.aVector();
    const Ordenamiento::Estadisticas e = Ordenamiento::quickSort(v, [&menor, descendente](const Aula& a, const Aula& b) {
        return descendente ? menor(b, a) : menor(a, b);
    });
    imprimirCursos(v);
    mostrarEstadisticas(e, v.size());
}

void Controlador::listarDocentesQuickSort() {
    Pantalla::titulo("Ordenar docentes con QuickSort");
    if (profesores.estaVacia()) { Pantalla::aviso("No hay profesores registrados."); return; }

    const int criterio = Entrada::elegir("Criterio de orden", {"Apellidos y nombres", "Número de cédula"});
    if (criterio == 0) return;
    std::vector<Profesor> v = profesores.aVector();
    const Ordenamiento::Estadisticas e = Ordenamiento::quickSort(v, [criterio](const Profesor& a, const Profesor& b) {
        if (criterio == 2) return a.getCedula() < b.getCedula();
        return claveApellido(a.nombreCompleto()) < claveApellido(b.nombreCompleto());
    });
    Tabla tabla({"#", "Cédula", "Apellidos", "Nombres"});
    tabla.alinear(0, Alineacion::DERECHA);
    for (size_t i = 0; i < v.size(); i++) {
        tabla.agregarFila({std::to_string(i + 1), v[i].getCedula(), v[i].getApellidos(), v[i].getNombres()});
    }
    tabla.imprimir();
    mostrarEstadisticas(e, v.size());
}

void Controlador::verParticionesQuickSort() {
    Pantalla::titulo("QuickSort paso a paso ",
                     "Amarillo = pivote en su lugar definitivo · azul = menores que el pivote · "
                     "durazno = mayores · gris = fuera del rango de esta partición.");
    if (cursos.getTamanio() < 2) { Pantalla::aviso("Se necesitan al menos 2 cursos registrados."); return; }

    std::vector<std::string> nrcs;
    cursos.recorrer([&nrcs](const Aula& a) { nrcs.push_back(a.getNrc()); });

    // Con NRC muy largos las filas no caben: se muestra solo el resumen de cada particion
    size_t anchoFila = 12;
    for (const std::string& n : nrcs) anchoFila += Texto::ancho(n) + 2;
    const bool dibujar = anchoFila <= Pantalla::ANCHO + 30;

    if (dibujar) {
        std::cout << "  " << Estilo::tenue(Texto::ajustar("inicial", 12));
        for (const std::string& n : nrcs) std::cout << " " << n << " ";
        std::cout << "\n";
    }

    Ordenamiento::QuickSort<std::string> qs([](const std::string& a, const std::string& b) {
        return compararNrc(a, b) < 0;
    });
    int numero = 1;
    qs.observar([&numero, dibujar](const std::vector<std::string>& v, int inicio, int fin, int pivote) {
        const std::string etiqueta = "p" + std::to_string(numero++) + " [" + std::to_string(inicio) + ".." +
                                     std::to_string(fin) + "]";
        if (!dibujar) {
            std::cout << "  " << Estilo::tenue(Texto::ajustar(etiqueta, 12)) << "pivote "
                      << Estilo::negrita(v[pivote], Tono::AMARILLO) << " queda en la posición " << pivote
                      << Estilo::tenue("  (" + std::to_string(pivote - inicio) + " menores, " +
                                       std::to_string(fin - pivote) + " mayores)") << "\n";
            return;
        }
        std::string linea;
        for (int i = 0; i < static_cast<int>(v.size()); i++) {
            const std::string celda = " " + v[i] + " ";
            if (i == pivote) linea += Estilo::negrita("[" + v[i] + "]", Tono::AMARILLO);
            else if (i < inicio || i > fin) linea += Estilo::pintar(celda, Tono::BORDE);
            else if (i < pivote) linea += Estilo::pintar(celda, Tono::AZUL);
            else linea += Estilo::pintar(celda, Tono::DURAZNO);
        }
        std::cout << "  " << Estilo::tenue(Texto::ajustar(etiqueta, 12)) << linea << "\n";
    });
    qs.ordenar(nrcs);

    std::cout << "  " << Estilo::tenue(Texto::ajustar("final", 12));
    for (const std::string& n : nrcs) std::cout << Estilo::pintar(" " + n + " ", Tono::VERDE);
    std::cout << "\n";
    mostrarEstadisticas(qs.estadisticas(), nrcs.size());
}

// =====================================================================================
//  Arbol n-ario
// =====================================================================================

void Controlador::menuArbol() {
    Menu menu("Árbol n-ario", "");
    menu.agregar("Ver la jerarquía", " ", [this] { verArbolProyecto(); })
        .salida("Volver");
    menu.ejecutar();
}

void Controlador::construirArbol(ArbolNario& arbol) {
    NodoArbol* raiz = arbol.getRaiz();
    NodoArbol* ramaDocentes = raiz->agregarHijo("Docentes");
    NodoArbol* ramaHorario  = raiz->agregarHijo("Horario semanal");
    NodoArbol* ramaMaterias = raiz->agregarHijo("Catálogo de materias");

    std::vector<Profesor> docentes = profesores.aVector();
    Ordenamiento::quickSort(docentes, [](const Profesor& x, const Profesor& y) {
        return claveApellido(x.nombreCompleto()) < claveApellido(y.nombreCompleto());
    });
    for (const Profesor& p : docentes) ramaDocentes->agregarHijo(p.nombreCompleto() + " [" + p.getCedula() + "]");
    for (int d = LUNES; d <= VIERNES; d++) ramaHorario->agregarHijo(etiquetaDia(static_cast<DiaSemana>(d)));
    materias.recorrer([&](const Materia& m) { ramaMaterias->agregarHijo(m.getNombre() + " [" + m.getId() + "]"); });

    std::vector<Aula> ordenados = cursosOrdenadosPorNrc();
    for (const Aula& a : ordenados) {
        Profesor* p = buscarProfesor(a.getCedulaProfesor());
        const std::string materia = nombreMateria(a.getIdMateria());
        const std::string horario = etiquetaDia(a.getDia()) + " " + a.getHorario().toString();
        if (p) {
            ramaDocentes->hijoOCrear(p->nombreCompleto() + " [" + p->getCedula() + "]")
                ->hijoOCrear(materia)->agregarHijo("NRC " + a.getNrc() + " · " + horario);
        }
        ramaMaterias->hijoOCrear(materia + " [" + a.getIdMateria() + "]")
            ->agregarHijo("NRC " + a.getNrc() + " · " + nombreProfesor(a.getCedulaProfesor()));
    }

    Ordenamiento::quickSort(ordenados, [](const Aula& x, const Aula& y) {
        if (x.getDia() != y.getDia()) return x.getDia() < y.getDia();
        return x.getHorario().getHoraInicioMinutos() < y.getHorario().getHoraInicioMinutos();
    });
    for (const Aula& a : ordenados) {
        ramaHorario->hijoOCrear(etiquetaDia(a.getDia()))
            ->agregarHijo(a.getHorario().toString() + " · NRC " + a.getNrc() + " · " + nombreMateria(a.getIdMateria()));
    }
}

void Controlador::verArbolProyecto() {
    Pantalla::titulo("Árbol n-ario del sistema");
    ArbolNario arbol("ESPE");
    construirArbol(arbol);
    // Se imprime en un flujo temporal para sangrar cada linea y pintar las ramas
    std::ostringstream dibujo;
    arbol.imprimir(dibujo);
    std::istringstream lineas(dibujo.str());
    std::string linea;
    std::cout << "\n";
    while (std::getline(lineas, linea)) {
        // Las ramas son espacios y los caracteres │ ├ └ ─ (en UTF-8 empiezan con el byte 0xE2 y ocupan 3)
        const unsigned char INICIO_RECUADRO = 0xE2;
        size_t inicioTexto = 0;
        while (inicioTexto < linea.size()) {
            if (linea[inicioTexto] == ' ') inicioTexto++;
            else if (static_cast<unsigned char>(linea[inicioTexto]) == INICIO_RECUADRO) inicioTexto += 3;
            else break;
        }
        if (inicioTexto > linea.size()) inicioTexto = linea.size();
        std::cout << "  " << Estilo::pintar(linea.substr(0, inicioTexto), Tono::BORDE)
                  << (inicioTexto == 0 ? Estilo::negrita(linea, Tono::NARANJA) : linea.substr(inicioTexto)) << "\n";
    }
    Pantalla::lineaEnBlanco();
    Pantalla::tarjetas({{"Nodos", std::to_string(arbol.totalNodos())},
                        {"Hojas", std::to_string(arbol.totalHojas())},
                        {"Altura", std::to_string(arbol.altura())}});
    abrirVentanaArbol(arbol, "Árbol n-ario del sistema", "");
}

void Controlador::buscarEnArbol() {
    Pantalla::titulo("Buscar en el árbol n-ario", "Busca en todos los nodos (NRC, docente, materia, día) sin "
                                                  "distinguir mayúsculas y muestra la ruta desde la raíz.");
    std::string texto;
    if (!Entrada::pedirTexto("Texto a buscar (0 = volver): ", texto, [](const std::string& t) -> std::string {
            return !t.empty() && Texto::ancho(t) <= 60 ? "" : "Escriba entre 1 y 60 caracteres.";
        })) return;

    ArbolNario arbol("ESPE");
    construirArbol(arbol);
    const std::vector<std::vector<std::string>> rutas = arbol.buscar(texto);
    if (rutas.empty()) {
        Pantalla::aviso("No se encontró \"" + texto + "\" en el árbol.");
        return;
    }
    Pantalla::exito(std::to_string(rutas.size()) + " coincidencia(s):");
    for (const auto& r : rutas) {
        std::string linea;
        for (size_t i = 0; i < r.size(); i++) {
            linea += (i ? " -> " : "") +
                     (i + 1 == r.size() ? Estilo::negrita(r[i], Tono::VERDE) : Estilo::tenue(r[i]));
        }
        std::cout << "    " << linea << "\n";
    }
    abrirVentanaArbol(arbol, "Búsqueda en el árbol: \"" + texto + "\"", texto);
}
