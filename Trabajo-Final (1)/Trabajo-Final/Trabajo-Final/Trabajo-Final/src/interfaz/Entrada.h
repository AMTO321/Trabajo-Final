#ifndef ENTRADA_H
#define ENTRADA_H

#include <string>
#include <vector>
#include <functional>

// Lectura de datos del teclado. Todo se lee como una linea completa (getline) y luego se
// valida, asi una letra donde se esperaba un numero nunca deja a std::cin en estado de error.
// Si la entrada se cierra (Ctrl+D) se lanza std::runtime_error y main cierra el programa.
//
// Convencion en todo el sistema: escribir 0 cancela la operacion y vuelve atras.
class Entrada {
public:
    // Revisa un texto: devuelve "" si es valido o el mensaje de error que se mostrara
    using Revisor = std::function<std::string(const std::string&)>;

    static std::string leerLinea(const std::string& mensaje);
    static int leerEntero(const std::string& mensaje, int minimo, int maximo);
    static bool confirmar(const std::string& mensaje);

    // Pide un texto hasta que 'revisar' no encuentre errores. Devuelve false si el usuario escribe 0.
    static bool pedirTexto(const std::string& mensaje, std::string& destino, Revisor revisar);

    // Muestra una lista numerada y devuelve la posicion elegida (1..n) o 0 para cancelar.
    // Con muchas opciones la lista se acomoda en columnas.
    static int elegir(const std::string& pregunta, const std::vector<std::string>& opciones);
    static void mostrarOpciones(const std::string& titulo, const std::vector<std::string>& opciones);
};

#endif
