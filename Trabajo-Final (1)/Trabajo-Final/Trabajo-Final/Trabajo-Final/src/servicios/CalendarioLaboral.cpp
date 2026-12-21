#include "CalendarioLaboral.h"
#include "validacion.h"
#include <cstdio>
#include <fstream>

namespace {

// Numero de dias desde 1970-01-01 (algoritmo "days from civil")
long aNumero(const std::string& fecha) {
    int a, m, d;
    Fechas::separar(fecha, a, m, d);
    if (m <= 2) a--;
    long era = a / 400;
    long anioEra = a - era * 400;
    long diaAnio = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long diaEra = anioEra * 365 + anioEra / 4 - anioEra / 100 + diaAnio;
    return era * 146097 + diaEra - 719468;
}

std::string deNumero(long n) {
    n += 719468;
    long era = n / 146097;
    long diaEra = n - era * 146097;
    long anioEra = (diaEra - diaEra / 1460 + diaEra / 36524 - diaEra / 146096) / 365;
    long diaAnio = diaEra - (365 * anioEra + anioEra / 4 - anioEra / 100);
    long mp = (5 * diaAnio + 2) / 153;
    int dia = static_cast<int>(diaAnio - (153 * mp + 2) / 5 + 1);
    int mes = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    int anio = static_cast<int>(anioEra + era * 400 + (mes <= 2 ? 1 : 0));
    return Fechas::crear(anio, mes, dia);
}

int diaSemana(const std::string& fecha) {      // 0 = domingo ... 6 = sabado
    return static_cast<int>((aNumero(fecha) + 4) % 7);
}

// Traslado de un feriado aislado: sabado -> viernes, domingo -> lunes,
// martes -> lunes anterior, miercoles y jueves -> viernes de la misma semana.
std::string trasladar(const std::string& fecha) {
    switch (diaSemana(fecha)) {
        case 6: return Fechas::sumarDias(fecha, -1);
        case 0: return Fechas::sumarDias(fecha, 1);
        case 2: return Fechas::sumarDias(fecha, -1);
        case 3: return Fechas::sumarDias(fecha, 2);
        case 4: return Fechas::sumarDias(fecha, 1);
    }
    return fecha;
}

}

// ---------------------------------------------------------------- fechas

int Fechas::diasDelMes(int anio, int mes) {
    static const int dias[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool bisiesto = (anio % 4 == 0 && anio % 100 != 0) || anio % 400 == 0;
    return dias[mes - 1] + (mes == 2 && bisiesto ? 1 : 0);
}

std::string Fechas::crear(int anio, int mes, int dia) {
    int maximo = diasDelMes(anio, mes);
    char buffer[40];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", anio, mes, dia > maximo ? maximo : dia);
    return buffer;
}

void Fechas::separar(const std::string& fecha, int& anio, int& mes, int& dia) {
    anio = std::stoi(fecha.substr(0, 4));
    mes = std::stoi(fecha.substr(5, 2));
    dia = std::stoi(fecha.substr(8, 2));
}

std::string Fechas::sumarDias(const std::string& fecha, int dias) {
    return deNumero(aNumero(fecha) + dias);
}

int Fechas::diasEntre(const std::string& desde, const std::string& hasta) {
    return static_cast<int>(aNumero(hasta) - aNumero(desde));
}

std::string Fechas::nombreDiaSemana(const std::string& fecha) {
    static const char* nombres[7] = {"DOMINGO", "LUNES", "MARTES", "MIERCOLES", "JUEVES", "VIERNES", "SABADO"};
    return nombres[diaSemana(fecha)];
}

bool Fechas::leerFlexible(const std::string& texto, std::string& fecha) {
    std::string f = Validacion::trim(texto);
    if (f.size() == 10 && f[2] == '/' && f[5] == '/')
        f = f.substr(6, 4) + "-" + f.substr(3, 2) + "-" + f.substr(0, 2);
    if (!Validacion::validarFecha(f)) return false;
    fecha = f;
    return true;
}

// ---------------------------------------------------------------- feriados de Ecuador

// Algoritmo de Butcher (calendario gregoriano)
std::string CalendarioLaboral::domingoDePascua(int anio) {
    int a = anio % 19, b = anio / 100, c = anio % 100;
    int d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
    int h = (19 * a + b - d - g + 15) % 30;
    int i = c / 4, k = c % 4;
    int l = (32 + 2 * e + 2 * i - h - k) % 7;
    int m = (a + 11 * h + 22 * l) / 451;
    int n = h + l - 7 * m + 114;
    return Fechas::crear(anio, n / 31, n % 31 + 1);
}

std::vector<DiaLibre> CalendarioLaboral::feriadosNacionales(int anio) {
    std::vector<DiaLibre> lista;
    auto poner = [&lista](const std::string& fecha, const char* nombre) {
        lista.push_back({fecha, fecha, nombre});
    };
    std::string pascua = domingoDePascua(anio);

    // Anio Nuevo, Carnaval, Viernes Santo y Navidad no se trasladan
    poner(Fechas::crear(anio, 1, 1), "Anio Nuevo");
    poner(Fechas::sumarDias(pascua, -48), "Carnaval");
    poner(Fechas::sumarDias(pascua, -47), "Carnaval");
    poner(Fechas::sumarDias(pascua, -2), "Viernes Santo");
    poner(trasladar(Fechas::crear(anio, 5, 1)), "Dia del Trabajo");
    poner(trasladar(Fechas::crear(anio, 5, 24)), "Batalla de Pichincha");
    poner(trasladar(Fechas::crear(anio, 8, 10)), "Primer Grito de Independencia");
    poner(trasladar(Fechas::crear(anio, 10, 9)), "Independencia de Guayaquil");

    // El 2 y 3 de noviembre son seguidos y la ley les da reglas propias
    std::string difuntos = Fechas::crear(anio, 11, 2);
    std::string cuenca = Fechas::crear(anio, 11, 3);
    switch (diaSemana(difuntos)) {
        case 2: difuntos = Fechas::crear(anio, 11, 1); cuenca = Fechas::crear(anio, 11, 2); break; // mar-mie -> lun-mar
        case 3: difuntos = cuenca; cuenca = Fechas::crear(anio, 11, 4); break;                     // mie-jue -> jue-vie
        case 5: cuenca = difuntos; difuntos = Fechas::crear(anio, 11, 1); break;                   // vie-sab -> jue-vie
        case 6: difuntos = Fechas::crear(anio, 11, 1); cuenca = Fechas::crear(anio, 11, 4); break; // sab-dom -> vie y lun
        case 0: difuntos = cuenca; cuenca = Fechas::crear(anio, 11, 4); break;                     // dom-lun -> lun-mar
    }
    poner(difuntos, "Dia de los Difuntos");
    poner(cuenca, "Independencia de Cuenca");
    poner(Fechas::crear(anio, 12, 25), "Navidad");
    return lista;
}

std::string CalendarioLaboral::motivoNoLaborable(const std::string& fecha) const {
    int anio, mes, dia;
    Fechas::separar(fecha, anio, mes, dia);
    for (const DiaLibre& f : feriadosNacionales(anio)) {
        if (f.inicio == fecha) return f.descripcion;
    }
    const DiaLibre* extra = extras.buscarPtr([&fecha](const DiaLibre& d) {
        return d.inicio <= fecha && fecha <= d.fin;
    });
    if (extra) return extra->descripcion;

    int ds = diaSemana(fecha);
    if (ds == 6) return "sabado";
    if (ds == 0) return "domingo";
    return "";
}

// ---------------------------------------------------------------- dias libres agregados a mano

bool CalendarioLaboral::agregar(const DiaLibre& d) {
    if (!Validacion::validarFecha(d.inicio) || !Validacion::validarFecha(d.fin) ||
        !Validacion::validarTextoLibre(d.descripcion, 3, 60)) return false;
    int dias = Fechas::diasEntre(d.inicio, d.fin) + 1;
    if (dias < 1 || dias > MAX_DIAS_RANGO) return false;
    if (extras.existe([&d](const DiaLibre& e) { return e.inicio == d.inicio && e.fin == d.fin; })) return false;
    extras.insertar(d);
    extras.ordenar([](const DiaLibre& a, const DiaLibre& b) { return a.inicio < b.inicio; });
    return true;
}

bool CalendarioLaboral::quitar(size_t indice) {
    DiaLibre* d = extras.obtenerPtr(indice);
    if (!d) return false;
    std::string inicio = d->inicio, fin = d->fin;
    return extras.eliminar([&](const DiaLibre& e) { return e.inicio == inicio && e.fin == fin; });
}

int CalendarioLaboral::cargar(const std::string& archivo) {
    std::ifstream entrada(archivo);
    std::string linea;
    int invalidas = 0;
    while (std::getline(entrada, linea)) {
        linea = Validacion::trim(linea);
        if (linea.empty()) continue;
        std::vector<std::string> c = Validacion::dividir(linea, ',');
        if (c.size() != 3 || !agregar({c[0], c[1], c[2]})) invalidas++;
    }
    return invalidas;
}

bool CalendarioLaboral::guardar(const std::string& archivo) const {
    std::ofstream salida(archivo);
    if (!salida.is_open()) return false;
    extras.recorrer([&salida](const DiaLibre& d) {
        salida << d.inicio << "," << d.fin << "," << d.descripcion << "\n";
    });
    return true;
}
