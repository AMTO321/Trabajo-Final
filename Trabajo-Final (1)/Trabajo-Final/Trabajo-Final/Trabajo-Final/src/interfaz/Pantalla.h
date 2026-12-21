#ifndef PANTALLA_H
#define PANTALLA_H

#include <string>
#include <vector>
#include <functional>
#include "Estilo.h"

// Todo lo que se dibuja en la consola pasa por aqui: encabezado, titulos, mensajes,
// recuadros y pausas. Asi la apariencia es la misma en todo el sistema.
//
// Modo INTERACTIVO (programa normal): limpia la pantalla, muestra la ruta de navegacion
// ("ESPE ▸ Administracion ▸ ...") y hace una pausa despues de cada accion.
// Modo NO interactivo (pruebas): no limpia ni pausa, solo imprime.
class Pantalla {
private:
    static bool interactiva;
    static std::vector<std::string> ruta;
    static std::function<std::string()> estado;

    static void mensaje(const std::string& simbolo, Tono tono, const std::string& texto);

public:
    static const size_t ANCHO = 92;

    static void configurar(bool modoInteractivo);
    static bool esInteractiva();
    static void fijarEstado(std::function<std::string()> proveedor);   // texto a la derecha del encabezado

    // Ruta de navegacion (usar con la clase Seccion)
    static void entrar(const std::string& seccion);
    static void salir();

    static void limpiar();
    static void pausa();
    static void encabezado();

    static void titulo(const std::string& texto, const std::string& subtitulo = "");
    static void subtitulo(const std::string& texto);
    static void exito(const std::string& texto);
    static void error(const std::string& texto);
    static void aviso(const std::string& texto);
    static void info(const std::string& texto);
    static void parrafo(const std::string& texto);
    static void dato(const std::string& etiqueta, const std::string& valor);
    static void separador();
    static void lineaEnBlanco();

    // Recuadro con titulo y lineas de contenido
    static void caja(const std::string& titulo, const std::vector<std::string>& lineas,
                     Tono tono = Tono::NARANJA);
    // Tarjetas pequenas lado a lado: {titulo, valor}
    static void tarjetas(const std::vector<std::pair<std::string, std::string>>& datos);

    static std::string barra(double proporcion, size_t columnas, Tono tono);
};

// Agrega un nombre a la ruta de navegacion mientras exista (RAII):
//   { Seccion s("Administracion"); ... }   // al salir del bloque se quita sola
class Seccion {
public:
    explicit Seccion(const std::string& nombre) { Pantalla::entrar(nombre); }
    ~Seccion() { Pantalla::salir(); }
    Seccion(const Seccion&) = delete;
    Seccion& operator=(const Seccion&) = delete;
};

#endif
