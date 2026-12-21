// Nucleo del controlador: carga y guardado de archivos, altas, busquedas internas
// y las pantallas pequenas de seleccion que usan las demas areas.
#include "controlador.h"
#include "validacion.h"
#include "Entrada.h"
#include "Pantalla.h"
#include "Tabla.h"
#include "Reloj.h"
#include <iostream>
#include <fstream>

namespace {
const char* ARCHIVO_PROFESORES  = "profesores.txt";
const char* ARCHIVO_MATERIAS    = "materias.txt";
const char* ARCHIVO_CURSOS      = "cursos.txt";
const char* ARCHIVO_ASISTENCIAS = "asistencias.txt";
const char* ARCHIVO_CAMPUS      = "campus.txt";

const size_t CAMPOS_CURSO_ANTIGUO = 6;   // nrc,materia,cedula,dia,inicio,fin
const size_t CAMPOS_CURSO = 7;           // ... + bloque del campus
const size_t CAMPOS_ASISTENCIA = 6;
const int CREDITOS_POR_DEFECTO = 4;
const int CREDITOS_MAXIMOS = 99;

// Materias que se ofrecen al crear un curso
struct MateriaCatalogo { const char* id; const char* nombre; };
const MateriaCatalogo CATALOGO_MATERIAS[] = {
    { "CALC101", "Cálculo" },
    { "EDIF201", "Ecuaciones Diferenciales" },
    { "FISI101", "Física" },
    { "ALGE101", "Álgebra Lineal" },
    { "CALV201", "Cálculo Vectorial" },
    { "ESTA101", "Estadística" },
    { "METN201", "Métodos Numéricos" },
    { "QUIM101", "Química" },
    { "AD33",    "Estructura de Datos" }
};
const int TOTAL_CATALOGO = sizeof(CATALOGO_MATERIAS) / sizeof(CATALOGO_MATERIAS[0]);

void avisarLineasInvalidas(const std::string& archivo, int cantidad) {
    if (cantidad > 0) {
        Pantalla::aviso(std::to_string(cantidad) + " línea(s) inválida(s) o duplicada(s) ignorada(s) en " +
                        archivo + ".");
    }
}

bool estadoCoherente(const std::string& tipo, const std::string& estado) {
    if (tipo == "ENTRADA") return estado == "PUNTUAL" || estado == "ATRASO";
    if (tipo == "SALIDA") return estado == "REGISTRADA";
    return false;
}
}

// =====================================================================================
//  Construccion
// =====================================================================================

// El campus se carga antes que los cursos porque cada curso indica su bloque
Controlador::Controlador(const std::string& prefijoArchivos) : prefijoArchivos(prefijoArchivos) {
    cargarCampus();
    cargarProfesores();
    cargarMaterias();
    cargarCursos();
    cargarAsistencias();
    cargarFeriados();
}

std::string Controlador::ruta(const char* nombreBase) const {
    return prefijoArchivos + nombreBase;
}

const ListaDoble<Profesor>& Controlador::getProfesores() const { return profesores; }
const ListaDoble<Materia>& Controlador::getMaterias() const { return materias; }
const ListaDoble<Aula>& Controlador::getCursos() const { return cursos; }
const ListaDoble<RegistroAsistencia>& Controlador::getRegistros() const { return registros; }
const MapaCampus& Controlador::getCampus() const { return campus; }

// =====================================================================================
//  Archivos
// =====================================================================================

void Controlador::cargarProfesores() {
    std::ifstream archivo(ruta(ARCHIVO_PROFESORES));
    if (!archivo.is_open()) return;

    std::string linea;
    int invalidas = 0;
    while (std::getline(archivo, linea)) {
        linea = Validacion::trim(linea);
        if (linea.empty()) continue;

        const std::vector<std::string> c = Validacion::dividir(linea, ',');
        if (c.size() != 3 || !Validacion::validarCedula(c[0]) ||
            !Validacion::validarNombrePersona(c[1]) || !Validacion::validarNombrePersona(c[2]) ||
            buscarProfesor(c[0]) != nullptr) {
            invalidas++;
            continue;
        }
        agregarProfesor(Profesor(c[0], c[1], c[2]));
    }
    avisarLineasInvalidas(ruta(ARCHIVO_PROFESORES), invalidas);
}

void Controlador::guardarProfesores() const {
    std::ofstream archivo(ruta(ARCHIVO_PROFESORES));
    if (!archivo.is_open()) {
        Pantalla::error("No se pudo escribir " + ruta(ARCHIVO_PROFESORES) + ".");
        return;
    }
    profesores.recorrer([&archivo](const Profesor& p) {
        archivo << p.getCedula() << "," << p.getNombres() << "," << p.getApellidos() << "\n";
    });
}

void Controlador::cargarMaterias() {
    std::ifstream archivo(ruta(ARCHIVO_MATERIAS));
    if (!archivo.is_open()) return;

    std::string linea;
    int invalidas = 0;
    while (std::getline(archivo, linea)) {
        linea = Validacion::trim(linea);
        if (linea.empty()) continue;

        const std::vector<std::string> c = Validacion::dividir(linea, ',');
        if (c.size() != 3 || !Validacion::validarIdMateria(c[0]) ||
            !Validacion::validarTextoLibre(c[1], 3, 60) ||
            !Validacion::soloNumeros(c[2]) || c[2].size() > 2 ||
            std::stoi(c[2]) < 1 || std::stoi(c[2]) > CREDITOS_MAXIMOS || buscarMateria(c[0]) != nullptr) {
            invalidas++;
            continue;
        }
        materias.insertar(Materia(c[0], c[1], std::stoi(c[2])));
    }
    avisarLineasInvalidas(ruta(ARCHIVO_MATERIAS), invalidas);
}

void Controlador::guardarMaterias() const {
    std::ofstream archivo(ruta(ARCHIVO_MATERIAS));
    if (!archivo.is_open()) {
        Pantalla::error("No se pudo escribir " + ruta(ARCHIVO_MATERIAS) + ".");
        return;
    }
    materias.recorrer([&archivo](const Materia& m) {
        archivo << m.getId() << "," << m.getNombre() << "," << m.getCreditos() << "\n";
    });
}

// Formato: nrc,materia,cedula,DIA,inicioMin,finMin[,bloque]
// Se aceptan lineas sin bloque (formato anterior) y de 8 campos (version mas antigua).
void Controlador::cargarCursos() {
    std::ifstream archivo(ruta(ARCHIVO_CURSOS));
    if (!archivo.is_open()) return;

    std::string linea;
    int invalidas = 0;
    while (std::getline(archivo, linea)) {
        linea = Validacion::trim(linea);
        if (linea.empty()) continue;

        std::vector<std::string> c = Validacion::dividir(linea, ',');
        if (c.size() == 8) {          // version antigua con dos columnas que ya no se usan
            c.erase(c.begin() + 4);
            c.erase(c.begin() + 2);
        }
        if (c.size() == CAMPOS_CURSO_ANTIGUO) c.push_back("");
        if (c.size() != CAMPOS_CURSO) { invalidas++; continue; }

        DiaSemana dia;
        if (!Validacion::validarNrc(c[0]) || !buscarMateria(c[1]) || !buscarProfesor(c[2]) ||
            !parseDia(c[3], dia) ||
            !Validacion::soloNumeros(c[4]) || !Validacion::soloNumeros(c[5]) ||
            c[4].size() > 4 || c[5].size() > 4 ||
            (!c[6].empty() && !campus.existePunto(c[6]))) {
            invalidas++;
            continue;
        }
        const IntervaloHorario horario(std::stoi(c[4]), std::stoi(c[5]));
        if (!horario.esFranjaOficial() || buscarCurso(c[0]) != nullptr ||
            buscarChoqueDeHorario(dia, horario, "") != nullptr) {
            invalidas++;
            continue;
        }
        agregarCurso(Aula(c[0], c[1], c[2], dia, horario, c[6]));
    }
    avisarLineasInvalidas(ruta(ARCHIVO_CURSOS), invalidas);
}

void Controlador::guardarCursos() const {
    std::ofstream archivo(ruta(ARCHIVO_CURSOS));
    if (!archivo.is_open()) {
        Pantalla::error("No se pudo escribir " + ruta(ARCHIVO_CURSOS) + ".");
        return;
    }
    cursos.recorrer([&archivo](const Aula& a) {
        archivo << a.getNrc() << "," << a.getIdMateria() << "," << a.getCedulaProfesor() << ","
                << nombreDia(a.getDia()) << ","
                << a.getHorario().getHoraInicioMinutos() << "," << a.getHorario().getHoraFinMinutos();
        if (a.tieneBloque()) archivo << "," << a.getCodigoBloque();
        archivo << "\n";
    });
}

void Controlador::cargarAsistencias() {
    std::ifstream archivo(ruta(ARCHIVO_ASISTENCIAS));
    if (!archivo.is_open()) return;

    std::string linea;
    int invalidas = 0;
    while (std::getline(archivo, linea)) {
        linea = Validacion::trim(linea);
        if (linea.empty()) continue;

        const std::vector<std::string> c = Validacion::dividir(linea, ',');
        int minutos = 0;
        if (c.size() != CAMPOS_ASISTENCIA || !Validacion::validarFecha(c[0]) ||
            !Validacion::parsearHora(c[1], minutos) ||
            !Validacion::validarCedula(c[2]) || !Validacion::validarNrc(c[3]) ||
            !estadoCoherente(c[4], c[5]) ||
            buscarRegistro(c[0], c[3], c[4]) != nullptr) {      // mismo marcado repetido
            invalidas++;
            continue;
        }
        if (c[4] == "ENTRADA") {
            const Aula* curso = buscarCurso(c[3]);
            if (curso && buscarIngresoDeOtroProfesor(c[0], c[2], curso->getHorario()) != nullptr) {
                invalidas++;
                continue;
            }
        }
        registros.insertar(RegistroAsistencia(c[0], c[1], c[2], c[3], c[4], c[5]));
    }
    avisarLineasInvalidas(ruta(ARCHIVO_ASISTENCIAS), invalidas);
}

void Controlador::guardarAsistenciaArchivo(const RegistroAsistencia& r) const {
    std::ofstream archivo(ruta(ARCHIVO_ASISTENCIAS), std::ios::app);
    if (!archivo.is_open()) {
        Pantalla::error("No se pudo escribir " + ruta(ARCHIVO_ASISTENCIAS) + ".");
        return;
    }
    archivo << r.toCsv() << "\n";
}

void Controlador::cargarCampus() {
    avisarLineasInvalidas(ruta(ARCHIVO_CAMPUS), campus.cargar(ruta(ARCHIVO_CAMPUS)));
}

bool Controlador::guardarCampus() const {
    if (campus.guardar(ruta(ARCHIVO_CAMPUS))) return true;
    Pantalla::error("No se pudo escribir " + ruta(ARCHIVO_CAMPUS) + ".");
    return false;
}

// =====================================================================================
//  Altas y busquedas internas
// =====================================================================================

// El dato se guarda en la lista doble y la tabla hash apunta a ese mismo nodo
void Controlador::agregarProfesor(const Profesor& p) {
    profesores.insertar(p);
    indiceProfesores.insertar(p.getCedula(), profesores.getCola()->getDatoPtr());
}

void Controlador::agregarCurso(const Aula& a) {
    cursos.insertar(a);
    indiceCursos.insertar(a.getNrc(), cursos.getCola()->getDatoPtr());
}

Profesor* Controlador::buscarProfesor(const std::string& cedula) {
    Profesor** encontrado = indiceProfesores.buscar(cedula);
    return encontrado ? *encontrado : nullptr;
}

Materia* Controlador::buscarMateria(const std::string& id) {
    return materias.buscarPtr([&id](const Materia& m) { return m.getId() == id; });
}

Aula* Controlador::buscarCurso(const std::string& nrc) {
    Aula** encontrado = indiceCursos.buscar(nrc);
    return encontrado ? *encontrado : nullptr;
}

const RegistroAsistencia* Controlador::buscarRegistro(const std::string& fecha, const std::string& nrc,
                                                      const std::string& tipo) const {
    return registros.buscarPtr([&](const RegistroAsistencia& r) {
        return r.getFecha() == fecha && r.getNrc() == nrc && r.getTipo() == tipo;
    });
}

// Curso (distinto de nrcExcluido) que ya ocupa ese dia y franja
const Aula* Controlador::buscarChoqueDeHorario(DiaSemana dia, const IntervaloHorario& h,
                                               const std::string& nrcExcluido) const {
    return cursos.buscarPtr([&](const Aula& a) {
        return a.getNrc() != nrcExcluido && a.ocupaHorario(dia, h);
    });
}

// Ingreso de OTRO profesor ese dia en un horario que se cruza con h
const RegistroAsistencia* Controlador::buscarIngresoDeOtroProfesor(const std::string& fecha, const std::string& cedula,
                                                                   const IntervaloHorario& h) const {
    return registros.buscarPtr([&](const RegistroAsistencia& r) -> bool {
        if (r.getFecha() != fecha || r.getTipo() != "ENTRADA" || r.getCedula() == cedula) return false;
        const Aula* a = cursos.buscarPtr([&r](const Aula& c) { return c.getNrc() == r.getNrc(); });
        return a != nullptr && a->getHorario().seCruzaCon(h);
    });
}

std::vector<Aula> Controlador::cursosDelProfesor(const std::string& cedula) const {
    std::vector<Aula> propios;
    cursos.recorrer([&](const Aula& a) {
        if (a.getCedulaProfesor() == cedula) propios.push_back(a);
    });
    return propios;
}

// =====================================================================================
//  Textos para mostrar
// =====================================================================================

std::string Controlador::nombreMateria(const std::string& id) {
    Materia* m = buscarMateria(id);
    return m ? m->getNombre() : "(materia desconocida)";
}

std::string Controlador::nombreProfesor(const std::string& cedula) {
    Profesor* p = buscarProfesor(cedula);
    return p ? p->nombreCompleto() : "(profesor desconocido)";
}

std::string Controlador::nombreBloque(const std::string& codigo) const {
    if (codigo.empty()) return "—";
    const std::string nombre = campus.nombreDe(codigo);
    return nombre.empty() ? codigo : nombre;
}

std::string Controlador::textoReloj() const {
    const Instante t = Reloj::ahora();
    DiaSemana d;
    const std::string dia = Reloj::aDiaSemana(t.diaSemana, d) ? etiquetaDia(d) : "Fin de semana";
    const std::string modo = Reloj::estaSimulando() ? "SIMULADO" : "REAL";
    return "Fecha: " + t.fecha + " " + IntervaloHorario::textoHora(t.minutos) + " (" + dia + ") [" + modo + "]";
}

void Controlador::mostrarEstadoReloj() const {
    const Instante t = Reloj::ahora();
    DiaSemana d;
    const std::string dia = Reloj::aDiaSemana(t.diaSemana, d) ? nombreDia(d) : std::string("FIN DE SEMANA");
    Pantalla::info(std::string(Reloj::estaSimulando() ? "[SIMULADO] " : "[REAL] ") + t.fecha + " " +
                   IntervaloHorario::textoHora(t.minutos) + " (" + dia + ")");
}

void Controlador::imprimirCursos(const std::vector<Aula>& lista) {
    Tabla tabla({"NRC", "Materia", "Día", "Horario", "Bloque", "Docente"});
    tabla.alinear(0, Alineacion::DERECHA).limitar(1, 26).limitar(5, 28);
    for (const Aula& a : lista) {
        tabla.agregarFila({a.getNrc(), nombreMateria(a.getIdMateria()), etiquetaDia(a.getDia()),
                           a.getHorario().toString(), nombreBloque(a.getCodigoBloque()),
                           nombreProfesor(a.getCedulaProfesor())});
    }
    tabla.imprimir();
}

// =====================================================================================
//  Selecciones del usuario
// =====================================================================================

Profesor* Controlador::seleccionarProfesor() {
    if (profesores.estaVacia()) {
        Pantalla::aviso("No hay profesores registrados.");
        return nullptr;
    }
    Pantalla::subtitulo("Profesores");
    Tabla tabla({"#", "Cédula", "Docente"});
    tabla.alinear(0, Alineacion::DERECHA);
    int i = 1;
    profesores.recorrer([&](const Profesor& p) {
        tabla.agregarFila({std::to_string(i++), p.getCedula(), p.nombreCompleto()});
    });
    tabla.imprimir();
    const int op = Entrada::leerEntero("Seleccione un profesor (0 = cancelar): ", 0,
                                       static_cast<int>(profesores.getTamanio()));
    return op == 0 ? nullptr : profesores.obtenerPtr(op - 1);
}

bool Controlador::seleccionarMateriaDeCatalogo(Materia& materia) {
    std::vector<std::string> opciones;
    for (int i = 0; i < TOTAL_CATALOGO; i++) {
        std::string texto = CATALOGO_MATERIAS[i].nombre;
        if (!buscarMateria(CATALOGO_MATERIAS[i].id)) texto += Estilo::tenue("  (nueva)");
        opciones.push_back(texto);
    }
    const int op = Entrada::elegir("Materias del catálogo", opciones);
    if (op == 0) return false;

    const MateriaCatalogo& elegida = CATALOGO_MATERIAS[op - 1];
    Materia* existente = buscarMateria(elegida.id);
    materia = existente ? *existente : Materia(elegida.id, elegida.nombre, CREDITOS_POR_DEFECTO);
    return true;
}

Aula* Controlador::seleccionarCurso() {
    if (cursos.estaVacia()) {
        Pantalla::aviso("No hay cursos registrados.");
        return nullptr;
    }
    Pantalla::subtitulo("Cursos");
    Tabla tabla({"#", "NRC", "Materia", "Horario", "Docente"});
    tabla.alinear(0, Alineacion::DERECHA).limitar(2, 26).limitar(4, 28);
    int i = 1;
    cursos.recorrer([&](const Aula& a) {
        tabla.agregarFila({std::to_string(i++), a.getNrc(), nombreMateria(a.getIdMateria()),
                           etiquetaDia(a.getDia()) + " " + a.getHorario().toString(),
                           nombreProfesor(a.getCedulaProfesor())});
    });
    tabla.imprimir();
    const int op = Entrada::leerEntero("Seleccione un curso (0 = cancelar): ", 0,
                                       static_cast<int>(cursos.getTamanio()));
    return op == 0 ? nullptr : cursos.obtenerPtr(op - 1);
}

Profesor* Controlador::identificarProfesor() {
    const std::string cedula = Entrada::leerLinea("Cédula del docente (0 = volver): ");
    if (cedula == "0") return nullptr;
    if (!Validacion::validarCedula(cedula)) {
        Pantalla::error("La cédula ingresada no es válida.");
        return nullptr;
    }
    Profesor* p = buscarProfesor(cedula);
    if (!p) {
        Pantalla::error("No hay ningún docente registrado con esa cédula.");
        return nullptr;
    }
    Pantalla::exito("Bienvenido, " + p->getNombres() + " " + p->getApellidos() + ".");
    return p;
}

Aula* Controlador::seleccionarCursoDeProfesor(const Profesor& prof) {
    std::vector<Aula*> propios;
    for (Nodo<Aula>* nodo = cursos.getCabeza(); nodo; nodo = nodo->getSiguiente()) {
        if (nodo->getDatoPtr()->getCedulaProfesor() == prof.getCedula()) propios.push_back(nodo->getDatoPtr());
    }
    if (propios.empty()) {
        Pantalla::aviso("No tiene cursos asignados.");
        return nullptr;
    }
    std::vector<std::string> opciones;
    for (Aula* a : propios) {
        opciones.push_back("NRC " + a->getNrc() + " · " + nombreMateria(a->getIdMateria()) + " · " +
                           etiquetaDia(a->getDia()) + " " + a->getHorario().toString());
    }
    const int op = Entrada::elegir("Sus cursos", opciones);
    return op == 0 ? nullptr : propios[op - 1];
}

// Pide dia y franja hasta que la franja este libre. false si el usuario cancela.
bool Controlador::pedirDiaYFranja(const std::string& cedula, const std::string& nrcExcluido,
                                  DiaSemana& dia, IntervaloHorario& horario) {
    while (true) {
        std::vector<std::string> dias;
        for (int d = LUNES; d <= VIERNES; d++) dias.push_back(etiquetaDia(static_cast<DiaSemana>(d)));
        const int d = Entrada::elegir("Día de clase", dias);
        if (d == 0) return false;
        const DiaSemana diaElegido = static_cast<DiaSemana>(d - 1);

        Pantalla::subtitulo("Franjas del " + etiquetaDia(diaElegido));
        Tabla tabla({"#", "Horario", "Estado"});
        tabla.alinear(0, Alineacion::DERECHA);
        int libres = 0;
        for (int i = 1; i <= IntervaloHorario::totalFranjas(); i++) {
            const IntervaloHorario fr = IntervaloHorario::franja(i);
            const Aula* ocupa = buscarChoqueDeHorario(diaElegido, fr, nrcExcluido);
            if (!ocupa) libres++;
            tabla.agregarFila({std::to_string(i), fr.toString(),
                               ocupa ? Estilo::pintar("Ocupado · NRC " + ocupa->getNrc(), Tono::ROJO)
                                     : Estilo::pintar("Libre", Tono::VERDE)});
        }
        tabla.imprimir();
        if (libres == 0) {
            Pantalla::error("El " + etiquetaDia(diaElegido) + " no tiene franjas libres. Elija otro día.");
            continue;
        }
        const int f = Entrada::leerEntero("Franja (0 = cancelar): ", 0, IntervaloHorario::totalFranjas());
        if (f == 0) return false;
        const IntervaloHorario horarioElegido = IntervaloHorario::franja(f);

        const Aula* choque = buscarChoqueDeHorario(diaElegido, horarioElegido, nrcExcluido);
        if (choque) {
            if (choque->getCedulaProfesor() == cedula) {
                Pantalla::error("El profesor ya tiene el NRC " + choque->getNrc() + " (" +
                                nombreMateria(choque->getIdMateria()) + ") el " + etiquetaDia(choque->getDia()) +
                                " de " + choque->getHorario().toString() + ". Elija otro horario.");
            } else {
                Pantalla::error("El " + etiquetaDia(choque->getDia()) + " de " + choque->getHorario().toString() +
                                " ya está ocupado por el NRC " + choque->getNrc() + " (" +
                                nombreMateria(choque->getIdMateria()) + ") del profesor " +
                                nombreProfesor(choque->getCedulaProfesor()) +
                                ". Dos profesores no pueden coincidir el mismo día a la misma hora.");
            }
            continue;
        }
        dia = diaElegido;
        horario = horarioElegido;
        return true;
    }
}

// Bloque donde se dicta un curso. Solo se ofrecen los lugares con aulas: en la entrada, el
// parqueadero o el bar no se dan clases. Sin lugares disponibles el curso queda sin bloque.
bool Controlador::seleccionarBloque(std::string& codigo) {
    codigo = "";
    std::vector<std::string> codigos, opciones;
    for (const PuntoCampus& p : campus.getPuntos()) {
        if (!MapaCampus::tieneAulas(p.codigo)) continue;
        codigos.push_back(p.codigo);
        opciones.push_back(Texto::ajustar(p.codigo, 4) + p.nombre);
    }
    if (codigos.empty()) return true;
    const int op = Entrada::elegir("Lugar del campus donde se dicta", opciones);
    if (op == 0) return false;
    codigo = codigos[op - 1];
    return true;
}

// Muestra los lugares una sola vez y pide dos numeros. false si se cancela con 0.
bool Controlador::seleccionarDosPuntos(const std::string& primero, const std::string& segundo,
                                       std::string& codigoA, std::string& codigoB) {
    const std::vector<PuntoCampus>& puntos = campus.getPuntos();
    if (puntos.empty()) {
        Pantalla::aviso("El mapa del campus está vacío. Revise el archivo " + ruta(ARCHIVO_CAMPUS) + ".");
        return false;
    }
    std::vector<std::string> opciones;
    for (const PuntoCampus& p : puntos) opciones.push_back(Texto::ajustar(p.codigo, 4) + p.nombre);
    Entrada::mostrarOpciones("Lugares del campus", opciones);
    const int total = static_cast<int>(puntos.size());
    const int a = Entrada::leerEntero(primero + ": ", 0, total);
    if (a == 0) return false;
    const int b = Entrada::leerEntero(segundo + ": ", 0, total);
    if (b == 0) return false;
    codigoA = puntos[a - 1].codigo;
    codigoB = puntos[b - 1].codigo;
    return true;
}
