// Tabla de pagos y dias laborables de Ecuador.
#include "controlador.h"
#include "Entrada.h"
#include "Menu.h"
#include "Pantalla.h"
#include "Tabla.h"
#include "Reloj.h"
#include "TablaPagos.h"
#include "validacion.h"
#include <iostream>
#include <cctype>

namespace {

const char* ARCHIVO_FERIADOS = "feriados.txt";
const int ANIO_MINIMO = 2000;
const int ANIO_MAXIMO = 2100;
const long long INTERES_MAXIMO_CENTESIMAS = 10000;   // 100 %

bool pedirFecha(const std::string& mensaje, std::string& fecha) {
    std::string texto;
    if (!Entrada::pedirTexto(mensaje + " (AAAA-MM-DD o DD/MM/AAAA, 0 = volver): ", texto,
                             [](const std::string& t) -> std::string {
            std::string convertida;
            return Fechas::leerFlexible(t, convertida) ? "" : "La fecha no es válida.";
        })) return false;
    return Fechas::leerFlexible(texto, fecha);
}

bool pedirRangoDeFechas(const std::string& etiqueta1, const std::string& etiqueta2,
                        std::string& inicio, std::string& fin) {
    if (!pedirFecha(etiqueta1, inicio)) return false;
    while (true) {
        if (!pedirFecha(etiqueta2, fin)) return false;
        if (fin >= inicio) return true;
        Pantalla::error("La fecha final no puede ser anterior a la inicial.");
    }
}

// "MIERCOLES" -> "Mié" para que la tabla quepa en pantalla
std::string diaCorto(const std::string& fecha) {
    const std::string dia = Fechas::nombreDiaSemana(fecha);
    if (dia == "MIERCOLES") return "Mié";
    if (dia == "SABADO") return "Sáb";
    if (dia.size() < 3) return dia;
    std::string corto = dia.substr(0, 3);   // "LUNES" -> "Lun"
    corto[1] = static_cast<char>(std::tolower(static_cast<unsigned char>(corto[1])));
    corto[2] = static_cast<char>(std::tolower(static_cast<unsigned char>(corto[2])));
    return corto;
}

std::string observacion(const Cuota& c) {
    switch (c.estado) {
        case EN_FECHA:       return Estilo::pintar("En fecha", Tono::VERDE);
        case RETRASADO:      return Estilo::pintar("Retrasado: " + c.motivo, Tono::AMARILLO);
        case ADELANTADO:     return Estilo::pintar("Adelantado (" + c.motivo + ")", Tono::ACUA);
        case FUERA_DE_RANGO: return Estilo::pintar("FUERA DEL MÁXIMO (" + c.motivo + ")", Tono::ROJO);
    }
    return "";
}

void imprimirTabla(const std::vector<Cuota>& cuotas, bool conInteres) {
    std::vector<std::string> titulos = {"No.", "Original", "Se paga", "Día", "Cuota"};
    if (conInteres) { titulos.push_back("Interés"); titulos.push_back("Capital"); }
    titulos.push_back("Saldo");
    titulos.push_back("Observación");

    Tabla tabla(titulos);
    tabla.alinear(0, Alineacion::DERECHA);
    for (size_t c = 4; c < titulos.size() - 1; c++) tabla.alinear(c, Alineacion::DERECHA);
    tabla.limitar(titulos.size() - 1, 32);

    long long total = 0, interes = 0;
    for (const Cuota& c : cuotas) {
        std::vector<std::string> fila = {std::to_string(c.numero), c.fechaOriginal, c.fechaPago,
                                         diaCorto(c.fechaPago), TablaPagos::textoDinero(c.valor)};
        if (conInteres) { fila.push_back(TablaPagos::textoDinero(c.interes)); fila.push_back(TablaPagos::textoDinero(c.capital)); }
        fila.push_back(TablaPagos::textoDinero(c.saldo));
        fila.push_back(observacion(c));
        tabla.agregarFila(fila);
        total += c.valor;
        interes += c.interes;
    }
    tabla.imprimir();
    Pantalla::dato("Cuotas", std::to_string(cuotas.size()));
    Pantalla::dato("Total a pagar", TablaPagos::textoDinero(total));
    if (conInteres) Pantalla::dato("Intereses", TablaPagos::textoDinero(interes));
}

std::string textoDiaLibre(const DiaLibre& d) {
    std::string texto = d.inicio;
    if (d.fin != d.inicio) texto += " a " + d.fin;
    else texto += " (" + Fechas::nombreDiaSemana(d.inicio) + ")";
    return texto + " · " + d.descripcion;
}

}

void Controlador::cargarFeriados() {
    const int invalidas = calendario.cargar(ruta(ARCHIVO_FERIADOS));
    if (invalidas > 0) {
        Pantalla::aviso(std::to_string(invalidas) + " línea(s) inválida(s) o duplicada(s) ignorada(s) en " +
                        ruta(ARCHIVO_FERIADOS) + ".");
    }
}

void Controlador::menuPagos() {
    Menu menu("Pagos ", "Las cuotas caen solo en días laborables de Ecuador (sin fines de semana, "
                                     "");
    menu.agregar("Registrar vacaciones o feriado local", " ", [this] { agregarDiaLibre(); })
        .agregar("Calcular las cuotas", " ", [this] { generarTablaPagos(); })
        .agregar("Eliminar un día libre registrado", " ", [this] { quitarDiaLibre(); })
        .agregar("Consultar feriados de un año", " ", [this] { verFeriados(); })
        .salida("Volver");
    menu.ejecutar();
}

void Controlador::generarTablaPagos() {
    Pantalla::titulo("Generar tabla de pagos", "");
    DatosPago datos = DatosPago();
    if (!pedirRangoDeFechas("Fecha inicial", "Fecha final", datos.fechaInicial, datos.fechaFinal)) return;

    datos.diaOriginal = Entrada::leerEntero("Día original de pago : ", 0, 31);
    if (datos.diaOriginal == 0) return;
    datos.diaMaximo = Entrada::leerEntero("Día máximo para pagar : ", 0, 31);
    if (datos.diaMaximo == 0) return;
    if (datos.diaMaximo < datos.diaOriginal)
        Pantalla::info("El máximo será el día " + std::to_string(datos.diaMaximo) + " del mes siguiente.");

    std::string texto;
    if (!Entrada::pedirTexto("Monto total : ", texto, [&datos](const std::string& t) -> std::string {
            if (TablaPagos::leerDinero(t, datos.monto) && datos.monto > 0) return "";
            return "Ingrese un monto positivo con máximo 2 decimales";
        })) return;
    while (true) {
        long long centesimas = 0;
        texto = Entrada::leerLinea("Interés anual en % : ");
        if (TablaPagos::leerDinero(texto, centesimas) && centesimas <= INTERES_MAXIMO_CENTESIMAS) {
            datos.interesAnual = centesimas / 100.0;
            break;
        }
        Pantalla::error("Ingrese un porcentaje entre 0 y 100.");
    }

    const std::vector<Cuota> cuotas = TablaPagos::generar(datos, calendario);
    if (cuotas.empty()) {
        Pantalla::aviso("Ningún día " + std::to_string(datos.diaOriginal) + " cae entre las fechas ingresadas.");
        return;
    }
    Pantalla::dato("Rango de pago", "del día " + std::to_string(datos.diaOriginal) + " al día " +
                   std::to_string(datos.diaMaximo) + (datos.diaMaximo < datos.diaOriginal ? " del mes siguiente" : "") +
                   " (máximo de la 1ra cuota: " + cuotas.front().fechaLimite + ")");
    imprimirTabla(cuotas, datos.interesAnual > 0);
}

void Controlador::verFeriados() {
    Pantalla::titulo("Feriados y días libres");
    const std::string hoy = Reloj::ahora().fecha;
    const int anio = Entrada::leerEntero("Año (por ejemplo " + hoy.substr(0, 4) + "): ", ANIO_MINIMO, ANIO_MAXIMO);

    Pantalla::subtitulo("Feriados nacionales de " + std::to_string(anio) + " (día de descanso, con traslados)");
    Tabla nacionales({"Fecha", "Día", "Feriado"});
    for (const DiaLibre& d : CalendarioLaboral::feriadosNacionales(anio)) {
        nacionales.agregarFila({d.inicio + (d.fin != d.inicio ? " a " + d.fin : ""), Fechas::nombreDiaSemana(d.inicio),
                                d.descripcion});
    }
    nacionales.imprimir();

    Pantalla::subtitulo("Días libres agregados");
    const std::string texto = std::to_string(anio);
    int total = 0;
    calendario.getExtras().recorrer([&](const DiaLibre& d) {
        if (d.inicio.substr(0, 4) > texto || d.fin.substr(0, 4) < texto) return;
        std::cout << "  - " << textoDiaLibre(d) << "\n";
        total++;
    });
    if (total == 0) Pantalla::parrafo("Ninguno.");
}

void Controlador::agregarDiaLibre() {
    Pantalla::titulo("Registrar vacaciones o feriado local");
    DiaLibre d;
    if (!pedirRangoDeFechas("Primer día libre", "Último día libre", d.inicio, d.fin)) return;
    if (Fechas::diasEntre(d.inicio, d.fin) >= CalendarioLaboral::MAX_DIAS_RANGO) {
        Pantalla::error("El periodo no puede pasar de " + std::to_string(+CalendarioLaboral::MAX_DIAS_RANGO) + " días.");
        return;
    }
    if (!Entrada::pedirTexto("Descripción (0 = volver): ", d.descripcion, [](const std::string& t) -> std::string {
            return Validacion::validarTextoLibre(Validacion::normalizarEspacios(t), 3, 60)
                       ? "" : "Use de 3 a 60 letras o números.";
        })) return;
    d.descripcion = Validacion::normalizarEspacios(d.descripcion);

    if (!calendario.agregar(d)) {
        Pantalla::aviso("Esas fechas ya estaban agregadas.");
        return;
    }
    if (!calendario.guardar(ruta(ARCHIVO_FERIADOS))) {
        Pantalla::error("No se pudo escribir " + ruta(ARCHIVO_FERIADOS) + ".");
        return;
    }
    Pantalla::exito("Guardado en " + ruta(ARCHIVO_FERIADOS) + ".");
}

void Controlador::quitarDiaLibre() {
    Pantalla::titulo("Eliminar un día libre agregado");
    const ListaDoble<DiaLibre>& extras = calendario.getExtras();
    if (extras.estaVacia()) { Pantalla::aviso("No hay días libres agregados."); return; }

    std::vector<std::string> opciones;
    extras.recorrer([&opciones](const DiaLibre& d) { opciones.push_back(textoDiaLibre(d)); });
    const int op = Entrada::elegir("Día libre a eliminar", opciones);
    if (op == 0) return;
    calendario.quitar(op - 1);
    if (!calendario.guardar(ruta(ARCHIVO_FERIADOS))) Pantalla::error("No se pudo escribir " + ruta(ARCHIVO_FERIADOS) + ".");
    else Pantalla::exito("Día libre eliminado.");
}
