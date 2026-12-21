// Area del profesor: marcado de entrada y salida, horario, recorrido del dia y ensayos.
#include "controlador.h"
#include "validacion.h"
#include "Entrada.h"
#include "Menu.h"
#include "Pantalla.h"
#include "Tabla.h"
#include "Reloj.h"
#include "Ordenamiento.h"
#include <iostream>

namespace {
const int MINUTOS_TOLERANCIA = 10;   // ingreso puntual: hasta 10 minutos despues del inicio
const int HORA_MINIMA_ENSAYO = 7 * 60;
const int HORA_MAXIMA_ENSAYO = 21 * 60;

bool porDiaYHora(const Aula& a, const Aula& b) {
    if (a.getDia() != b.getDia()) return a.getDia() < b.getDia();
    return a.getHorario().getHoraInicioMinutos() < b.getHorario().getHoraInicioMinutos();
}

std::string hora(int minutos) { return IntervaloHorario::textoHora(minutos); }
}

void Controlador::menuProfesor() {
    Menu menu("Profesor ", "Identifíquese con su cédula en cada opción.");
    menu.seccion("mi horario")
        .agregar("Mi recorrido del día", "Rutas entre clases (Dijkstra)", [this] { verRecorridoDelDia(); })
        .submenu("Ensayar horarios", "Pruebe una hora sin guardar nada", [this] { menuHorasDePrueba(); })
        .agregar("Mis clases", "Horario semanal ordenado", [this] { verMisCursos(); })
        .seccion("Asistencia")
        .agregar("Registrar salida", "En los últimos 10 min de clase", [this] { logoutProfesor(); })
        .agregar("Registrar entrada", "Puntual hasta 10 min después", [this] { loginProfesor(); })
        .salida("Volver al inicio");
    menu.ejecutar();
}

// =====================================================================================
//  Marcado real
// =====================================================================================

void Controlador::registrarMarcado(bool esIngreso) {
    Pantalla::titulo(esIngreso ? "Registro de entrada" : "Registro de salida");
    mostrarEstadoReloj();

    Profesor* prof = identificarProfesor();
    if (!prof) return;
    Aula* curso = seleccionarCursoDeProfesor(*prof);
    if (!curso) return;

    const Instante t = Reloj::ahora();
    DiaSemana hoy;
    if (!Reloj::aDiaSemana(t.diaSemana, hoy)) {
        Pantalla::error("Hoy es fin de semana, no hay clases.");
        return;
    }
    if (hoy != curso->getDia()) {
        Pantalla::error("El NRC " + curso->getNrc() + " se dicta los " + etiquetaDia(curso->getDia()) +
                        " y hoy es " + etiquetaDia(hoy) + ".");
        return;
    }

    const IntervaloHorario h = curso->getHorario();
    const std::string nrc = curso->getNrc();
    const std::string horaTexto = hora(t.minutos);
    const RegistroAsistencia* entradaHoy = buscarRegistro(t.fecha, nrc, "ENTRADA");

    if (esIngreso) {
        if (entradaHoy) {
            Pantalla::error("Ya registró su entrada hoy en el NRC " + nrc + " a las " + entradaHoy->getHora() + ".");
            return;
        }
        if (t.minutos < h.getHoraInicioMinutos()) {
            Pantalla::error("Aún no es hora. La clase inicia a las " + hora(h.getHoraInicioMinutos()) + ".");
            return;
        }
        if (!h.esIngresoPermitido(t.minutos)) {
            Pantalla::error("El plazo para registrar la entrada terminó a las " + hora(h.getHoraFinMinutos() - 1) +
                            ". La clase quedará como AUSENTE.");
            return;
        }
        const RegistroAsistencia* otro = buscarIngresoDeOtroProfesor(t.fecha, prof->getCedula(), h);
        if (otro) {
            Pantalla::error("El profesor " + nombreProfesor(otro->getCedula()) + " ya registró su entrada hoy a las " +
                            otro->getHora() + " (NRC " + otro->getNrc() + ") en ese mismo horario. " +
                            "Dos profesores no pueden coincidir el mismo día a la misma hora.");
            return;
        }
        const std::string estado = h.esIngresoValido(t.minutos) ? nombreEstado(PUNTUAL) : nombreEstado(ATRASO);
        const RegistroAsistencia r(t.fecha, horaTexto, prof->getCedula(), nrc, "ENTRADA", estado);
        registros.insertar(r);
        guardarAsistenciaArchivo(r);
        if (estado == nombreEstado(PUNTUAL)) Pantalla::exito("Entrada registrada a las " + horaTexto + ". Estado: PUNTUAL.");
        else Pantalla::aviso("Entrada registrada a las " + horaTexto + " con ATRASO.");
    } else {
        if (!entradaHoy) {
            Pantalla::error("Primero debe registrar su entrada en el NRC " + nrc + " hoy.");
            return;
        }
        if (buscarRegistro(t.fecha, nrc, "SALIDA")) {
            Pantalla::error("Ya registró su salida hoy en el NRC " + nrc + ".");
            return;
        }
        if (!h.esSalidaValido(t.minutos)) {
            Pantalla::error("La salida se registra entre las " + hora(h.getHoraFinMinutos() - 10) + " y las " +
                            hora(h.getHoraFinMinutos() - 1) + ".");
            return;
        }
        const RegistroAsistencia r(t.fecha, horaTexto, prof->getCedula(), nrc, "SALIDA", "REGISTRADA");
        registros.insertar(r);
        guardarAsistenciaArchivo(r);
        Pantalla::exito("Salida registrada a las " + horaTexto + " para el NRC " + nrc + ".");
    }
}

void Controlador::loginProfesor() { registrarMarcado(true); }
void Controlador::logoutProfesor() { registrarMarcado(false); }

// =====================================================================================
//  Horario y recorrido
// =====================================================================================

void Controlador::verMisCursos() {
    Pantalla::titulo("Mis clases");
    Profesor* prof = identificarProfesor();
    if (!prof) return;

    std::vector<Aula> propios = cursosDelProfesor(prof->getCedula());
    if (propios.empty()) {
        Pantalla::aviso("No tiene cursos asignados.");
        return;
    }
    Ordenamiento::quickSort(propios, porDiaYHora);

    Tabla tabla({"Día", "Horario", "NRC", "Materia", "Lugar"});
    DiaSemana anterior = propios.front().getDia();
    for (const Aula& a : propios) {
        if (a.getDia() != anterior) tabla.agregarSeparador();
        anterior = a.getDia();
        tabla.agregarFila({etiquetaDia(a.getDia()), a.getHorario().toString(), a.getNrc(),
                           nombreMateria(a.getIdMateria()), nombreBloque(a.getCodigoBloque())});
    }
    tabla.imprimir();
    Pantalla::info(std::to_string(propios.size()) + " clase(s) por semana.");
}

// Para cada par de clases seguidas del dia, Dijkstra calcula la ruta mas corta entre sus
// bloques y se verifica si el docente alcanza a llegar puntual caminando.
void Controlador::verRecorridoDelDia() {
    Pantalla::titulo("Mi recorrido del día",
                     "Ruta más corta entre clases seguidas (Dijkstra sobre el mapa del campus) y si alcanza "
                     "a llegar puntual caminando.");
    Profesor* prof = identificarProfesor();
    if (!prof) return;

    std::vector<std::string> dias;
    for (int d = LUNES; d <= VIERNES; d++) dias.push_back(etiquetaDia(static_cast<DiaSemana>(d)));
    const int elegido = Entrada::elegir("Día a revisar", dias);
    if (elegido == 0) return;
    const DiaSemana dia = static_cast<DiaSemana>(elegido - 1);

    std::vector<Aula> delDia;
    cursos.recorrer([&](const Aula& a) {
        if (a.getCedulaProfesor() == prof->getCedula() && a.getDia() == dia) delDia.push_back(a);
    });
    if (delDia.empty()) {
        Pantalla::aviso("No tiene clases el " + etiquetaDia(dia) + ".");
        return;
    }
    Ordenamiento::quickSort(delDia, porDiaYHora);

    Pantalla::subtitulo(etiquetaDia(dia) + " · " + std::to_string(delDia.size()) + " clase(s)");
    int metrosDelDia = 0;
    int alertas = 0;
    for (size_t i = 0; i < delDia.size(); i++) {
        const Aula& a = delDia[i];
        std::cout << "  " << Estilo::negrita("- " + a.getHorario().toString(), Tono::NARANJA) << "  "
                  << Estilo::pintar("NRC " + a.getNrc(), Tono::AMARILLO) << "  " << nombreMateria(a.getIdMateria())
                  << Estilo::tenue("  · " + nombreBloque(a.getCodigoBloque())) << "\n";
        if (i + 1 == delDia.size()) break;

        const Aula& siguiente = delDia[i + 1];
        const int libre = siguiente.getHorario().getHoraInicioMinutos() - a.getHorario().getHoraFinMinutos();
        const std::string barra = "  |   ";

        if (!a.tieneBloque() || !siguiente.tieneBloque()) {
            std::cout << barra << Estilo::tenue("Sin lugar registrado para una de las clases.") << "\n";
            continue;
        }
        const RutaCampus r = campus.ruta(a.getCodigoBloque(), siguiente.getCodigoBloque());
        if (!r.existe) {
            std::cout << barra << Estilo::pintar("No existe un camino entre esos lugares.", Tono::ROJO) << "\n";
            alertas++;
            continue;
        }
        metrosDelDia += r.metrosTotales;
        std::string recorrido;
        for (size_t k = 0; k < r.codigos.size(); k++) recorrido += (k ? " -> " : "") + r.codigos[k];
        std::cout << barra << Estilo::pintar("caminata " + std::to_string(r.metrosTotales) + " m · " +
                                             std::to_string(r.minutos) + " min", Tono::ACUA)
                  << Estilo::tenue("  (" + recorrido + ")") << "\n";

        std::string veredicto;
        if (r.metrosTotales == 0) {
            veredicto = Estilo::pintar("Misma ubicación, no necesita caminar.", Tono::VERDE);
        } else if (r.minutos <= libre) {
            veredicto = Estilo::pintar("Llega antes de que empiece la clase.", Tono::VERDE);
        } else if (r.minutos <= libre + MINUTOS_TOLERANCIA) {
            veredicto = Estilo::pintar("Llega puntual, dentro de los " + std::to_string(MINUTOS_TOLERANCIA) +
                                       " min de tolerancia (" + hora(siguiente.getHorario().getHoraInicioMinutos() +
                                       r.minutos - libre) + ").", Tono::VERDE);
        } else {
            veredicto = Estilo::pintar("Llegaría con ATRASO: necesita " + std::to_string(r.minutos) +
                                       " min y solo tiene " + std::to_string(libre + MINUTOS_TOLERANCIA) + ".",
                                       Tono::AMARILLO);
            alertas++;
        }
        std::cout << barra << veredicto << "\n";
    }
    Pantalla::lineaEnBlanco();
    Pantalla::dato("Distancia del día", std::to_string(metrosDelDia) + " m (" +
                   std::to_string(MapaCampus::minutosCaminando(metrosDelDia)) + " min caminando)");
    if (alertas == 0) Pantalla::exito("Su recorrido del " + etiquetaDia(dia) + " no tiene problemas.");
    else Pantalla::aviso(std::to_string(alertas) + " traslado(s) con problemas el " + etiquetaDia(dia) + ".");
}

// =====================================================================================
//  Ensayo de horarios (no guarda nada)
// =====================================================================================

void Controlador::menuHorasDePrueba() {
    Menu menu("prueba de horarios ", " ");
    menu.agregar("Ensayar hora de salida", " ", [this] { pruebaLogout(); })
        .agregar("Ensayar hora de entrada", " ", [this] { pruebaLogin(); })
        .salida("Volver");
    menu.ejecutar();
}

namespace {

bool pedirHoraFicticia(const std::string& mensaje, int& minutos) {
    while (true) {
        const std::string texto = Validacion::trim(Entrada::leerLinea(mensaje + " (ej. 07:05 o 7:05 am; 0 = volver): "));
        if (texto == "0") return false;
        int t = 0;
        if (!Validacion::parsearHoraFlexible(texto, t)) {
            Pantalla::error("Hora inválida.");
            continue;
        }
        if (t < HORA_MINIMA_ENSAYO || t > HORA_MAXIMA_ENSAYO) {
            Pantalla::error("El horario de clases va de 07:00 a 21:00. Ingrese una hora dentro de ese rango.");
            continue;
        }
        minutos = t;
        return true;
    }
}

bool evaluarIngresoPrueba(const IntervaloHorario& h, int t, bool& puntual) {
    const std::string texto = hora(t);
    if (t < h.getHoraInicioMinutos()) {
        Pantalla::error(texto + "  Aún no es hora. La clase inicia a las " + hora(h.getHoraInicioMinutos()) + ".");
        return false;
    }
    if (!h.esIngresoPermitido(t)) {
        Pantalla::error(texto + "  El plazo para registrar la entrada terminó a las " +
                        hora(h.getHoraFinMinutos() - 1) + ". Quedaría como ausente.");
        return false;
    }
    puntual = h.esIngresoValido(t);
    if (puntual) Pantalla::exito(texto + "  Entrada a tiempo.");
    else Pantalla::aviso(texto + "  Entrada con atraso.");
    return true;
}

bool evaluarSalidaPrueba(const IntervaloHorario& h, int t) {
    const std::string texto = hora(t);
    if (!h.esSalidaValido(t)) {
        Pantalla::error(texto + "  La salida se registra entre las " + hora(h.getHoraFinMinutos() - 10) +
                        " y las " + hora(h.getHoraFinMinutos() - 1) + ".");
        return false;
    }
    Pantalla::exito(texto + "  Salida a tiempo.");
    return true;
}

}

void Controlador::pruebaDeHora(bool esIngreso) {
    Pantalla::titulo(esIngreso ? "Ensayo de entrada" : "Ensayo de salida",
                     "No se guarda nada; solo se evalúa la hora, no el día.");
    Profesor* prof = identificarProfesor();
    if (!prof) return;
    Aula* curso = seleccionarCursoDeProfesor(*prof);
    if (!curso) return;

    while (true) {
        const IntervaloHorario h = curso->getHorario();
        const int inicio = h.getHoraInicioMinutos();
        const int fin = h.getHoraFinMinutos();

        Pantalla::subtitulo("NRC " + curso->getNrc() + " · " + nombreMateria(curso->getIdMateria()) + " · " +
                            etiquetaDia(curso->getDia()) + " " + h.toString());
        if (esIngreso) {
            Pantalla::dato("Entrada a tiempo", hora(inicio) + " a " + hora(inicio + MINUTOS_TOLERANCIA));
            Pantalla::dato("Entrada con atraso", hora(inicio + MINUTOS_TOLERANCIA + 1) + " a " + hora(fin - 1));
        } else {
            Pantalla::dato("Salida a tiempo", hora(fin - 10) + " a " + hora(fin - 1));
        }

        int t = 0;
        bool puntual = false;
        while (true) {
            if (esIngreso) {
                if (!pedirHoraFicticia("Hora de entrada", t)) return;
                if (evaluarIngresoPrueba(h, t, puntual)) break;
                Pantalla::info("Intente con otra hora de entrada.");
            } else {
                if (!pedirHoraFicticia("Hora de salida", t)) return;
                if (evaluarSalidaPrueba(h, t)) break;
                Pantalla::info("Intente con otra hora de salida.");
            }
        }

        Pantalla::dato("Resultado", esIngreso ? "Entrada " + hora(t) + " → " + (puntual ? "a tiempo" : "con atraso")
                                              : "Salida " + hora(t) + " → a tiempo");

        const int opcion = Entrada::elegir("¿Qué desea hacer?", {"Elegir un curso distinto",
                                                                 "Intentar otra vez con el mismo curso"});
        if (opcion == 0) return;
        if (opcion == 1) {
            Aula* otro = seleccionarCursoDeProfesor(*prof);
            if (otro) curso = otro;
        }
    }
}

void Controlador::pruebaLogin() { pruebaDeHora(true); }
void Controlador::pruebaLogout() { pruebaDeHora(false); }
