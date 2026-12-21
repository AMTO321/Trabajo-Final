#include "mini_test.h"
#include "fixture.h"
#include "TablaPagos.h"
#include "validacion.h"
#include <cmath>

namespace {
DatosPago datos(const char* ini, const char* fin, int original, int maximo, long long monto = 120000, double interes = 0) {
    DatosPago d = { ini, fin, original, maximo, monto, interes };
    return d;
}
bool descansa(const char* fecha) { return !CalendarioLaboral().esLaborable(fecha); }
}

TEST(Fechas_operaciones) {
    CHECK_EQ(Fechas::sumarDias("2026-12-31", 1), "2027-01-01");
    CHECK_EQ(Fechas::sumarDias("2028-03-01", -1), "2028-02-29");
    CHECK_EQ(Fechas::diasEntre("2026-01-01", "2027-01-01"), 365);
    CHECK_EQ(Fechas::crear(2027, 2, 31), "2027-02-28");
    for (std::string f = "2000-01-01"; f < "2100-12-31"; f = Fechas::sumarDias(f, 1)) {
        if (!Validacion::validarFecha(f) || Fechas::diasEntre(f, Fechas::sumarDias(f, 1)) != 1) CHECK_EQ(f, "fecha valida");
    }
    std::string f;
    CHECK(Fechas::leerFlexible("05/02/2027", f)); CHECK_EQ(f, "2027-02-05");
    CHECK(Fechas::leerFlexible("2027-02-05", f));
    CHECK_FALSE(Fechas::leerFlexible("30/02/2027", f));
    CHECK_FALSE(Fechas::leerFlexible("hoy", f));
}

TEST(Calendario_feriadosEcuador) {
    const char* libres[] = {
        "2026-01-01", "2026-02-16", "2026-02-17", "2026-04-03", "2026-05-01", "2026-05-25", "2026-08-10",
        "2026-10-09", "2026-11-02", "2026-11-03", "2026-12-25",
        "2027-01-01", "2027-02-08", "2027-02-09", "2027-03-26", "2027-04-30", "2027-05-24", "2027-08-09",
        "2027-10-08", "2027-11-01", "2027-11-02"
    };
    for (const char* f : libres) if (!descansa(f)) CHECK_EQ(std::string(f), "deberia ser feriado");
    CHECK_FALSE(descansa("2027-08-10"));    // martes trasladado al lunes
    CHECK_FALSE(descansa("2027-11-03"));
    CHECK_FALSE(descansa("2027-12-24"));    // Navidad no se traslada
}

TEST(Calendario_diasAgregados) {
    CalendarioLaboral c;
    CHECK(c.agregar({"2027-03-01", "2027-03-05", "Vacaciones"}));
    CHECK_FALSE(c.agregar({"2027-03-01", "2027-03-05", "Repetido"}));
    CHECK_FALSE(c.agregar({"2027-03-05", "2027-03-01", "Al reves"}));
    CHECK_FALSE(c.agregar({"2027-03-05", "2027-03-05", "con, coma"}));
    CHECK_EQ(c.motivoNoLaborable("2027-03-03"), "Vacaciones");
    CHECK(c.quitar(0));
    CHECK(c.esLaborable("2027-03-03"));
}

TEST(TablaPagos_retrasaYVuelveAlDiaOriginal) {
    std::vector<Cuota> t = TablaPagos::generar(datos("2027-01-01", "2027-04-30", 8, 12), CalendarioLaboral());
    CHECK_EQ(t.size(), 4u);
    CHECK_EQ(t[0].fechaPago, "2027-01-08"); CHECK_EQ(t[0].estado, EN_FECHA);
    CHECK_EQ(t[1].fechaPago, "2027-02-10"); CHECK_EQ(t[1].estado, RETRASADO);   // Carnaval 8 y 9
    CHECK_EQ(t[2].fechaPago, "2027-03-08"); CHECK_EQ(t[2].estado, EN_FECHA);    // vuelve al 8
}

TEST(TablaPagos_respetaElMaximo) {
    // 6-feb-2027 sabado, 8 y 9 Carnaval: hasta el dia 9 no hay laborable
    std::vector<Cuota> t = TablaPagos::generar(datos("2027-02-01", "2027-02-28", 6, 9), CalendarioLaboral());
    CHECK_EQ(t[0].estado, ADELANTADO); CHECK_EQ(t[0].fechaPago, "2027-02-05");
    // sin laborable antes ni despues dentro del periodo
    t = TablaPagos::generar(datos("2027-02-06", "2027-02-28", 6, 9), CalendarioLaboral());
    CHECK_EQ(t[0].estado, FUERA_DE_RANGO); CHECK_EQ(t[0].fechaPago, "2027-02-10");
    // maximo menor que el original = mes siguiente
    t = TablaPagos::generar(datos("2027-01-01", "2027-02-28", 30, 3), CalendarioLaboral());
    CHECK_EQ(t[0].fechaLimite, "2027-02-03"); CHECK_EQ(t[0].fechaPago, "2027-02-01");
    CHECK_EQ(t[1].fechaOriginal, "2027-02-28");                                 // febrero no tiene 30
    CHECK_EQ(t[1].fechaPago, "2027-02-26");                                     // domingo y fin del periodo
}

TEST(TablaPagos_propiedades) {
    CalendarioLaboral cal;
    for (int o = 1; o <= 31; o++) for (int m = 1; m <= 31; m++) {
        std::vector<Cuota> t = TablaPagos::generar(datos("2026-01-01", "2030-12-31", o, m, 1000001, 12.5), cal);
        long long capital = 0;
        bool bien = t.size() == 60;
        for (const Cuota& c : t) {
            capital += c.capital;
            bien = bien && cal.esLaborable(c.fechaPago) && c.valor >= 0 &&
                   (c.estado == FUERA_DE_RANGO || c.fechaPago <= c.fechaLimite);
        }
        if (!bien || capital != 1000001 || t.back().saldo != 0) CHECK_EQ(o * 100 + m, 0);
    }
}

TEST(TablaPagos_montos) {
    std::vector<Cuota> t = TablaPagos::generar(datos("2027-01-01", "2027-03-31", 5, 10, 10000), CalendarioLaboral());
    CHECK_EQ(t[0].valor, 3333); CHECK_EQ(t[2].valor, 3334);
    t = TablaPagos::generar(datos("2027-01-01", "2027-12-31", 5, 10, 100000, 12), CalendarioLaboral());
    CHECK_EQ(t[0].valor, 8885);      // 1000 al 12 % anual en 12 cuotas = 88.85
    CHECK_EQ(t[0].interes, 1000);
    long long c = 0;
    CHECK(TablaPagos::leerDinero("1500,5", c)); CHECK_EQ(c, 150050);
    CHECK_FALSE(TablaPagos::leerDinero("1.234", c));
    CHECK_FALSE(TablaPagos::leerDinero("-5", c));
    CHECK_EQ(TablaPagos::textoDinero(150005), "1500.05");
}

TEST(Controlador_generarTablaPagos) {
    ArchivosTemporales tmp;
    datosBasicos();
    Controlador c(ArchivosTemporales::prefijo());
    { Consola con("10/03/2027\n10/03/2027\nFeriado local\n"); c.agregarDiaLibre(); }
    CHECK_EQ(ArchivosTemporales::leer("feriados.txt").substr(0, 35), "2027-03-10,2027-03-10,Feriado local");
    Consola con("01/01/2027\n31/12/2026\n30/04/2027\n10\n15\nabc\n400\n0\n");
    c.generarTablaPagos();
    CHECK_CONTAINS(con.texto(), "no puede ser anterior");
    CHECK_CONTAINS(con.texto(), "2027-03-11");
    CHECK_CONTAINS(con.texto(), "Retrasado: Feriado local");
    CHECK_CONTAINS(con.texto(), "Total a pagar: 400.00");
}
