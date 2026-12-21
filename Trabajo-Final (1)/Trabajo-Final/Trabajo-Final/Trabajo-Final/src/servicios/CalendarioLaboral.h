#ifndef CALENDARIOLABORAL_H
#define CALENDARIOLABORAL_H

#include <string>
#include <vector>
#include "ListaDoble.h"

// Operaciones con fechas en texto "AAAA-MM-DD" (el mismo formato que usa el resto del sistema).
// En este formato, comparar los textos con < equivale a comparar las fechas.
namespace Fechas {
    int diasDelMes(int anio, int mes);
    std::string crear(int anio, int mes, int dia);       // recorta el dia si el mes es mas corto
    void separar(const std::string& fecha, int& anio, int& mes, int& dia);
    std::string sumarDias(const std::string& fecha, int dias);
    int diasEntre(const std::string& desde, const std::string& hasta);
    std::string nombreDiaSemana(const std::string& fecha);

    // Acepta AAAA-MM-DD o DD/MM/AAAA y la devuelve como AAAA-MM-DD
    bool leerFlexible(const std::string& texto, std::string& fecha);
}

// Rango de dias sin trabajo (un feriado es un rango de un solo dia).
struct DiaLibre {
    std::string inicio;
    std::string fin;
    std::string descripcion;
};

// Dias laborables de Ecuador: no cuentan los fines de semana, los feriados nacionales
// (calculados para cualquier anio con los traslados de ley) ni los dias libres
// agregados a mano: vacaciones, feriados locales o puentes por decreto.
class CalendarioLaboral {
private:
    ListaDoble<DiaLibre> extras;

public:
    static const int MAX_DIAS_RANGO = 120;

    static std::string domingoDePascua(int anio);
    static std::vector<DiaLibre> feriadosNacionales(int anio);

    // Devuelve cuantas lineas invalidas se ignoraron. Formato: inicio,fin,descripcion
    int cargar(const std::string& archivo);
    bool guardar(const std::string& archivo) const;

    bool agregar(const DiaLibre& d);          // false si es invalido o ya existe
    bool quitar(size_t indice);
    const ListaDoble<DiaLibre>& getExtras() const { return extras; }

    // Motivo por el que no se trabaja ese dia. Vacio si es laborable.
    std::string motivoNoLaborable(const std::string& fecha) const;
    bool esLaborable(const std::string& fecha) const { return motivoNoLaborable(fecha).empty(); }
};

#endif
