#ifndef CONTROLADOR_H
#define CONTROLADOR_H

#include <string>
#include <vector>
#include <functional>
#include "ListaDoble.h"
#include "TablaHash.h"
#include "Profesor.h"
#include "Materia.h"
#include "Aula.h"
#include "RegistroAsistencia.h"
#include "enumeracion.h"
#include "IntervaloHorario.h"
#include "CalendarioLaboral.h"
#include "MapaCampus.h"

class ArbolNario;

class Controlador {
private:
    // ---------------------------------------------------------------- datos
    ListaDoble<Profesor> profesores;
    ListaDoble<Materia> materias;
    ListaDoble<Aula> cursos;
    ListaDoble<RegistroAsistencia> registros;

    // Indices hash para buscar en O(1): clave -> puntero al dato dentro de su lista
    TablaHash<Profesor*> indiceProfesores;
    TablaHash<Aula*> indiceCursos;

    CalendarioLaboral calendario;
    MapaCampus campus;
    std::string prefijoArchivos;

    // ---------------------------------------------------------------- archivos
    std::string ruta(const char* nombreBase) const;
    void cargarProfesores();
    void guardarProfesores() const;
    void cargarMaterias();
    void guardarMaterias() const;
    void cargarCursos();
    void guardarCursos() const;
    void cargarAsistencias();
    void guardarAsistenciaArchivo(const RegistroAsistencia& r) const;
    void cargarFeriados();
    void cargarCampus();
    bool guardarCampus() const;

    // ---------------------------------------------------------------- altas y busquedas
    void agregarProfesor(const Profesor& p);
    void agregarCurso(const Aula& a);

    Profesor* buscarProfesor(const std::string& cedula);
    Materia* buscarMateria(const std::string& id);
    Aula* buscarCurso(const std::string& nrc);
    const RegistroAsistencia* buscarRegistro(const std::string& fecha, const std::string& nrc,
                                             const std::string& tipo) const;
    const Aula* buscarChoqueDeHorario(DiaSemana dia, const IntervaloHorario& h,
                                      const std::string& nrcExcluido) const;
    const RegistroAsistencia* buscarIngresoDeOtroProfesor(const std::string& fecha, const std::string& cedula,
                                                          const IntervaloHorario& h) const;
    std::vector<Aula> cursosDelProfesor(const std::string& cedula) const;

    // ---------------------------------------------------------------- textos para mostrar
    std::string nombreMateria(const std::string& id);
    std::string nombreProfesor(const std::string& cedula);
    std::string nombreBloque(const std::string& codigo) const;
    std::string textoReloj() const;
    void mostrarEstadoReloj() const;
    void imprimirCursos(const std::vector<Aula>& lista);

    // ---------------------------------------------------------------- selecciones del usuario
    Profesor* seleccionarProfesor();
    bool seleccionarMateriaDeCatalogo(Materia& materia);
    Aula* seleccionarCurso();
    Profesor* identificarProfesor();
    Aula* seleccionarCursoDeProfesor(const Profesor& p);
    bool pedirDiaYFranja(const std::string& cedula, const std::string& nrcExcluido,
                         DiaSemana& dia, IntervaloHorario& horario);
    bool seleccionarBloque(std::string& codigo);
    bool seleccionarDosPuntos(const std::string& primero, const std::string& segundo,
                              std::string& codigoA, std::string& codigoB);

    // ---------------------------------------------------------------- profesor
    void registrarMarcado(bool esIngreso);
    void pruebaDeHora(bool esIngreso);

    // ---------------------------------------------------------------- estructuras
    std::vector<Aula> cursosOrdenadosPorNrc() const;
    void construirArbol(ArbolNario& arbol);
    void imprimirRuta(const RutaCampus& ruta) const;
    void mostrarGrafo(const std::string& titulo, const std::string& origen, const std::string& destino,
                      const std::vector<Tramo>& nuevos = {}, const std::vector<Tramo>& cerrados = {}) const;

public:
    explicit Controlador(const std::string& prefijoArchivos = "");
    Controlador(const Controlador&) = delete;              // los indices guardan punteros:
    Controlador& operator=(const Controlador&) = delete;   // copiar los dejaria colgando

    const ListaDoble<Profesor>& getProfesores() const;
    const ListaDoble<Materia>& getMaterias() const;
    const ListaDoble<Aula>& getCursos() const;
    const ListaDoble<RegistroAsistencia>& getRegistros() const;
    const MapaCampus& getCampus() const;

    // Inicio
    void iniciar();
    void mostrarPortada();

    // Administracion
    void menuAdmin();
    void registrarProfesor();
    void eliminarProfesor();
    void crearCursoConNrc();
    void eliminarCurso();
    void menuListados();
    void listarProfesores();
    void listarMaterias();
    void listarCursos();

    // Profesor
    void menuProfesor();
    void loginProfesor();
    void logoutProfesor();
    void verMisCursos();
    void verRecorridoDelDia();
    void menuHorasDePrueba();
    void pruebaLogin();
    void pruebaLogout();

    // Busquedas y ordenamientos
    void menuEstructuras();
    void menuTablasHash();
    void buscarDocenteHash();
    void buscarCursoHash();
    void menuBusquedaBinaria();
    void buscarCursoBinario();
    void buscarDocentePorApellido();
    void menuQuickSort();
    void listarCursosQuickSort();
    void listarDocentesQuickSort();
    void verParticionesQuickSort();
    void menuArbol();
    void verArbolProyecto();
    void buscarEnArbol();

    // Grafo del campus (Dijkstra)
    void menuGrafos();
    void verRutaMasCorta();

    // Tabla de pagos
    void menuPagos();
    void generarTablaPagos();
    void verFeriados();
    void agregarDiaLibre();
    void quitarDiaLibre();
};

#endif
