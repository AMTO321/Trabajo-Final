// Area de administracion: docentes, cursos y reportes.
#include "controlador.h"
#include "validacion.h"
#include "GeneradorNrc.h"
#include "Entrada.h"
#include "Menu.h"
#include "Pantalla.h"
#include "Tabla.h"
#include <iostream>

void Controlador::menuAdmin() {
    Menu menu(" menu de administrador ", " ");
    menu.seccion("Datos")
        .submenu("Calendario de pagos", " ", [this] { menuPagos(); })
        .submenu("Estructura de datos del segundo parcial", " ", [this] { menuEstructuras(); })
        .submenu("Reportes", " ", [this] { menuListados(); })
        .seccion(" administrar Cursos")
        .agregar("Suprimir curso", " ", [this] { eliminarCurso(); })
        .agregar("Crear NRC", " ", [this] { crearCursoConNrc(); })
        .seccion("administrar profes")
        .agregar("eliminar profesor", " ", [this] { eliminarProfesor(); })
        .agregar("agregar profesor", " ", [this] { registrarProfesor(); })
        .salida("Volver al inicio");
    menu.ejecutar();
}

// =====================================================================================
//  Docentes
// =====================================================================================

void Controlador::registrarProfesor() {
    Pantalla::titulo("Inscribir profesor", "Escriba 0 en cualquier campo para cancelar.");

    std::string cedula;
    if (!Entrada::pedirTexto("Cédula: ", cedula, [this](const std::string& c) -> std::string {
            if (!Validacion::validarCedula(c)) return "La cédula ingresada no es válida (10 dígitos, provincia y dígito verificador).";
            if (buscarProfesor(c)) return "Ya existe un profesor registrado con esa cédula.";
            return "";
        })) return;

    std::string nombres, apellidos;
    auto revisarNombre = [](const std::string& campo) {
        return [campo](const std::string& t) -> std::string {
            if (Validacion::validarNombrePersona(Validacion::normalizarEspacios(t))) return "";
            return "El " + campo + " solo puede tener letras y espacios (2 a 50 caracteres).";
        };
    };
    if (!Entrada::pedirTexto("Nombres: ", nombres, revisarNombre("nombre"))) return;
    if (!Entrada::pedirTexto("Apellidos: ", apellidos, revisarNombre("apellido"))) return;
    nombres = Validacion::normalizarEspacios(nombres);
    apellidos = Validacion::normalizarEspacios(apellidos);

    agregarProfesor(Profesor(cedula, nombres, apellidos));
    guardarProfesores();
    Pantalla::exito("Profesor " + apellidos + " " + nombres + " registrado y guardado en " +
                    ruta("profesores.txt") + ".");
}

void Controlador::eliminarProfesor() {
    Pantalla::titulo("Retirar profesor", "Un docente con cursos asignados no se puede retirar.");
    Profesor* prof = seleccionarProfesor();
    if (!prof) return;

    const std::string cedula = prof->getCedula();
    const size_t asignados = cursos.contar([&cedula](const Aula& a) { return a.getCedulaProfesor() == cedula; });
    if (asignados > 0) {
        Pantalla::error("El profesor tiene " + std::to_string(asignados) +
                        " curso(s) asignado(s). Elimínelos o reasígnelos primero.");
        return;
    }
    if (!Entrada::confirmar("¿Retirar al profesor " + prof->nombreCompleto() + "?")) {
        Pantalla::info("Operación cancelada.");
        return;
    }
    indiceProfesores.eliminar(cedula);
    profesores.eliminar([&cedula](const Profesor& p) { return p.getCedula() == cedula; });
    guardarProfesores();
    Pantalla::exito("Profesor retirado.");
}

// =====================================================================================
//  Cursos
// =====================================================================================

void Controlador::crearCursoConNrc() {
    Pantalla::titulo("Crear curso", "Elija materia, docente, NRC, horario y lugar. 0 cancela en cualquier paso.");
    if (profesores.estaVacia()) {
        Pantalla::aviso("Necesita tener al menos un profesor registrado.");
        return;
    }

    Materia materia;
    if (!seleccionarMateriaDeCatalogo(materia)) return;
    const bool materiaNueva = (buscarMateria(materia.getId()) == nullptr);
    Profesor* profesor = seleccionarProfesor();
    if (!profesor) return;

    // Enter sin escribir nada acepta el NRC sugerido (el mayor registrado + 1)
    const std::string sugerido = GeneradorNrc::siguiente(cursos);
    const std::string pregunta = sugerido.empty() ? "NRC del curso: " : "NRC del curso (Enter = " + sugerido + "): ";
    std::string nrc;
    if (!Entrada::pedirTexto(pregunta, nrc, [this, &sugerido](const std::string& n) -> std::string {
            if (n.empty() && !sugerido.empty()) return "";
            if (!Validacion::validarNrc(n)) return "El NRC debe ser un número de 1 a 9 cifras sin ceros a la izquierda.";
            if (buscarCurso(n)) return "Ya existe un curso con el NRC " + n + ".";
            return "";
        })) return;
    if (nrc.empty()) nrc = sugerido;

    DiaSemana dia = LUNES;
    IntervaloHorario horario;
    if (!pedirDiaYFranja(profesor->getCedula(), "", dia, horario)) return;

    std::string bloque;
    if (!seleccionarBloque(bloque)) return;

    Pantalla::lineaEnBlanco();
    Pantalla::caja("Resumen del curso", {
        "NRC      " + Estilo::negrita(nrc, Tono::AMARILLO),
        "Materia  " + materia.getId() + " · " + materia.getNombre() +
            (materiaNueva ? Estilo::tenue("  (se registrará con el curso)") : ""),
        "Docente  " + profesor->nombreCompleto(),
        "Horario  " + etiquetaDia(dia) + " " + horario.toString(),
        "Lugar    " + nombreBloque(bloque),
    });
    if (!Entrada::confirmar("¿Guardar el curso?")) {
        Pantalla::info("Operación cancelada. No se creó ningún curso.");
        return;
    }

    if (materiaNueva) {
        materias.insertar(materia);
        guardarMaterias();
        Pantalla::exito("Materia " + materia.getNombre() + " registrada.");
    }
    agregarCurso(Aula(nrc, materia.getId(), profesor->getCedula(), dia, horario, bloque));
    guardarCursos();
    Pantalla::exito("Curso creado con NRC " + nrc + " y guardado en " + ruta("cursos.txt") + ".");
}

void Controlador::eliminarCurso() {
    Pantalla::titulo("Suprimir curso", "Un curso con asistencias registradas no se puede suprimir.");
    Aula* curso = seleccionarCurso();
    if (!curso) return;

    const std::string nrc = curso->getNrc();
    const bool conAsistencias = registros.existe([&nrc](const RegistroAsistencia& r) { return r.getNrc() == nrc; });
    if (conAsistencias) {
        Pantalla::error("El NRC " + nrc + " tiene asistencias registradas y no se puede eliminar.");
        return;
    }
    if (!Entrada::confirmar("¿Eliminar el NRC " + nrc + "?")) {
        Pantalla::info("Operación cancelada.");
        return;
    }
    indiceCursos.eliminar(nrc);
    cursos.eliminar([&nrc](const Aula& a) { return a.getNrc() == nrc; });
    guardarCursos();
    Pantalla::exito("Curso " + nrc + " eliminado.");
}

// =====================================================================================
//  Reportes
// =====================================================================================

void Controlador::menuListados() {
    Menu menu("Reportes", "Listados ordenados de la información registrada.");
    menu.agregar("Materias", "Por código", [this] { listarMaterias(); })
        .agregar("Cursos", "Por NRC", [this] { listarCursos(); })
        .agregar("Profesores", "Por apellido", [this] { listarProfesores(); })
        .salida("Volver");
    menu.ejecutar();
}

void Controlador::listarProfesores() {
    Pantalla::titulo("Profesores (" + std::to_string(profesores.getTamanio()) + ")");
    if (profesores.estaVacia()) { Pantalla::aviso("No hay profesores registrados."); return; }

    ListaDoble<Profesor> copia = profesores;
    copia.ordenar([](const Profesor& a, const Profesor& b) {
        if (a.getApellidos() != b.getApellidos()) return a.getApellidos() < b.getApellidos();
        return a.getNombres() < b.getNombres();
    });
    Tabla tabla({"Cédula", "Apellidos", "Nombres", "Cursos"});
    tabla.alinear(3, Alineacion::DERECHA);
    copia.recorrer([&](const Profesor& p) {
        const size_t total = cursos.contar([&p](const Aula& a) { return a.getCedulaProfesor() == p.getCedula(); });
        tabla.agregarFila({p.getCedula(), p.getApellidos(), p.getNombres(), std::to_string(total)});
    });
    tabla.imprimir();
}

void Controlador::listarMaterias() {
    Pantalla::titulo("Materias (" + std::to_string(materias.getTamanio()) + ")");
    if (materias.estaVacia()) { Pantalla::aviso("No hay materias registradas."); return; }

    ListaDoble<Materia> copia = materias;
    copia.ordenar([](const Materia& a, const Materia& b) { return a.getId() < b.getId(); });
    Tabla tabla({"Código", "Materia", "Créditos", "Cursos"});
    tabla.alinear(2, Alineacion::DERECHA).alinear(3, Alineacion::DERECHA);
    copia.recorrer([&](const Materia& m) {
        const size_t total = cursos.contar([&m](const Aula& a) { return a.getIdMateria() == m.getId(); });
        tabla.agregarFila({m.getId(), m.getNombre(), std::to_string(m.getCreditos()), std::to_string(total)});
    });
    tabla.imprimir();
}

void Controlador::listarCursos() {
    Pantalla::titulo("Cursos (" + std::to_string(cursos.getTamanio()) + ")");
    if (cursos.estaVacia()) { Pantalla::aviso("No hay cursos registrados."); return; }
    imprimirCursos(cursosOrdenadosPorNrc());
}
