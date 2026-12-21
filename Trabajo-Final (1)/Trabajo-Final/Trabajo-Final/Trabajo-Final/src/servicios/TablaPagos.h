#ifndef TABLAPAGOS_H
#define TABLAPAGOS_H

#include <string>
#include <vector>
#include "CalendarioLaboral.h"

struct DatosPago {
    std::string fechaInicial;
    std::string fechaFinal;
    int diaOriginal;        // dia del mes en que toca pagar (1-31)
    int diaMaximo;          // ultimo dia permitido; si es menor que el original, es del mes siguiente
    long long monto;        // en centavos, para no perder precision
    double interesAnual;    // porcentaje; 0 = sin interes
};

enum EstadoPago {
    EN_FECHA,       // el dia original es laborable
    RETRASADO,      // pasa al siguiente dia laborable
    ADELANTADO,     // no hay dia laborable hasta el maximo: se usa el laborable anterior
    FUERA_DE_RANGO  // tampoco hay uno anterior dentro del periodo: se paga despues del maximo
};

struct Cuota {
    int numero;
    std::string fechaOriginal;
    std::string fechaLimite;
    std::string fechaPago;
    EstadoPago estado;
    std::string motivo;         // por que no se pudo pagar el dia original
    long long valor, interes, capital, saldo;   // en centavos
};

class TablaPagos {
public:
    // Una cuota por cada mes cuyo dia original cae entre la fecha inicial y la final.
    // Cada mes se calcula desde el dia original, asi un retraso no afecta al mes siguiente.
    static std::vector<Cuota> generar(const DatosPago& datos, const CalendarioLaboral& calendario);

    static bool leerDinero(const std::string& texto, long long& centavos);   // "1500", "1500.5", "1500,50"
    static std::string textoDinero(long long centavos);
};

#endif
