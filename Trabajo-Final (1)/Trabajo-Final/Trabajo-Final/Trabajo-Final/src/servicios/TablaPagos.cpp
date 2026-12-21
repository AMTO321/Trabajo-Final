#include "TablaPagos.h"
#include "validacion.h"
#include <algorithm>
#include <cmath>

namespace {

const int MAX_BUSQUEDA = 1000;   // tope de dias a revisar, por si hay muchas vacaciones seguidas

void asignarFecha(Cuota& c, const DatosPago& datos, const CalendarioLaboral& calendario) {
    c.fechaPago = c.fechaOriginal;
    c.estado = EN_FECHA;
    c.motivo = calendario.motivoNoLaborable(c.fechaOriginal);
    if (c.motivo.empty()) return;

    // 1. Se retrasa hasta el siguiente dia laborable, sin pasar del maximo
    std::string f = Fechas::sumarDias(c.fechaOriginal, 1);
    for (; f <= c.fechaLimite; f = Fechas::sumarDias(f, 1)) {
        if (calendario.esLaborable(f)) { c.fechaPago = f; c.estado = RETRASADO; return; }
    }
    // 2. No hubo: ultimo dia laborable anterior, sin salir del periodo
    f = Fechas::sumarDias(c.fechaOriginal, -1);
    for (; f >= datos.fechaInicial; f = Fechas::sumarDias(f, -1)) {
        if (calendario.esLaborable(f)) { c.fechaPago = f; c.estado = ADELANTADO; return; }
    }
    // 3. Tampoco hubo: primer dia laborable despues del maximo
    c.estado = FUERA_DE_RANGO;
    f = Fechas::sumarDias(c.fechaLimite, 1);
    for (int i = 0; i < MAX_BUSQUEDA && !calendario.esLaborable(f); i++) f = Fechas::sumarDias(f, 1);
    c.fechaPago = f;
}

// Cuota fija (sistema frances). La ultima cuota absorbe la diferencia por redondeo.
void repartirMonto(std::vector<Cuota>& cuotas, long long monto, double interesAnual) {
    const double tasa = interesAnual / 100.0 / 12.0;
    const size_t n = cuotas.size();
    long long fija = tasa > 0
        ? std::llround(monto * tasa / (1.0 - std::pow(1.0 + tasa, -static_cast<double>(n))))
        : monto / static_cast<long long>(n);

    long long saldo = monto;
    for (size_t i = 0; i < n; i++) {
        Cuota& c = cuotas[i];
        c.interes = std::llround(saldo * tasa);
        c.capital = (i + 1 == n) ? saldo : std::max(0LL, std::min(saldo, fija - c.interes));
        c.valor = c.capital + c.interes;
        saldo -= c.capital;
        c.saldo = saldo;
    }
}

}

std::vector<Cuota> TablaPagos::generar(const DatosPago& datos, const CalendarioLaboral& calendario) {
    std::vector<Cuota> cuotas;
    int anio, mes, dia;
    Fechas::separar(datos.fechaInicial, anio, mes, dia);

    while (Fechas::crear(anio, mes, 1) <= datos.fechaFinal) {
        int anioSig = mes == 12 ? anio + 1 : anio;
        int mesSig = mes == 12 ? 1 : mes + 1;

        std::string original = Fechas::crear(anio, mes, datos.diaOriginal);
        if (original >= datos.fechaInicial && original <= datos.fechaFinal) {
            Cuota c = Cuota();
            c.numero = static_cast<int>(cuotas.size()) + 1;
            c.fechaOriginal = original;
            c.fechaLimite = datos.diaMaximo >= datos.diaOriginal
                ? Fechas::crear(anio, mes, datos.diaMaximo)
                : Fechas::crear(anioSig, mesSig, datos.diaMaximo);
            c.fechaLimite = std::min(c.fechaLimite, datos.fechaFinal);
            asignarFecha(c, datos, calendario);
            cuotas.push_back(c);
        }
        anio = anioSig;
        mes = mesSig;
    }
    if (!cuotas.empty()) repartirMonto(cuotas, datos.monto, datos.interesAnual);
    return cuotas;
}

bool TablaPagos::leerDinero(const std::string& texto, long long& centavos) {
    std::string t = Validacion::trim(texto);
    size_t punto = t.find_first_of(".,");
    std::string entero = t.substr(0, punto);
    std::string decimales = punto == std::string::npos ? "0" : t.substr(punto + 1);
    if (!Validacion::soloNumeros(entero) || !Validacion::soloNumeros(decimales) ||
        entero.size() > 9 || decimales.size() > 2) return false;
    if (decimales.size() == 1) decimales += "0";
    centavos = std::stoll(entero) * 100 + std::stoll(decimales);
    return true;
}

std::string TablaPagos::textoDinero(long long centavos) {
    std::string dec = std::to_string(centavos % 100);
    return std::to_string(centavos / 100) + "." + (dec.size() == 1 ? "0" : "") + dec;
}
