#ifndef ESTILO_H
#define ESTILO_H

#include <string>

// Paleta de colores de la interfaz: tonos calidos tipo "tierra" (ambar, naranja, oliva)
// sobre fondo oscuro.
enum class Tono {
    TEXTO,
    TENUE,
    BORDE,
    OSCURO,     // letra sobre las etiquetas de color
    BARRA,      // fondo de la barra superior
    NARANJA,
    AZUL,
    ACUA,
    TURQUESA,
    VERDE,
    AMARILLO,
    DURAZNO,
    ROJO,
    ROSA
};

// Colores de la terminal con secuencias ANSI de 24 bits (true color).
// Si los colores estan desactivados (pruebas, salida redirigida a un archivo, variable
// NO_COLOR) todas las funciones devuelven el texto sin ningun codigo extra.
class Estilo {
private:
    static bool colores;
    static std::string codigo(Tono tono, bool deFondo = false);

public:
    static void activarColores(bool activar);
    static bool coloresActivos();

    static std::string pintar(const std::string& texto, Tono tono);
    static std::string negrita(const std::string& texto, Tono tono = Tono::TEXTO);
    static std::string tenue(const std::string& texto);
    static std::string cursiva(const std::string& texto, Tono tono = Tono::TENUE);
    // Texto con color de FONDO (una "etiqueta" solida). Sin colores queda el texto tal cual.
    static std::string etiqueta(const std::string& texto, Tono fondo, Tono letra = Tono::OSCURO,
                                bool enNegrita = true);
};

#endif
